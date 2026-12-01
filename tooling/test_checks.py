"""Contract tests for reports, prerequisites, timeouts and selection."""
import contextlib
import io
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from checks import CheckFailure, LEVELS, Runner


class RunnerTests(unittest.TestCase):
    def test_budget_and_overrides(self):
        from jobs import job_budget

        with patch('jobs.available_cpus', return_value=8), patch.dict('os.environ', {'CHECK_JOBS': '3'}):
            self.assertEqual(job_budget(), 3)
            self.assertEqual(job_budget(6), 6)
            self.assertEqual(job_budget(12), 8)
            with self.assertRaises(ValueError):
                job_budget(0)

    def test_affinity_and_inherited_cpu_quota(self):
        from jobs import available_cpus

        files = {
            '/proc/self/cgroup': '0::/runner/task',
            '/sys/fs/cgroup/runner/task/cpu.max': 'max 100000',
            '/sys/fs/cgroup/runner/cpu.max': '250000 100000',
        }

        def read(path):
            if str(path) not in files:
                raise FileNotFoundError(path)
            return files[str(path)]

        with patch('jobs.os.sched_getaffinity', return_value=set(range(8))), \
                patch('jobs.Path.read_text', autospec=True, side_effect=read):
            self.assertEqual(available_cpus(), 2)
            files['/sys/fs/cgroup/runner/cpu.max'] = '50000 100000'
            self.assertEqual(available_cpus(), 1)

    def test_allocations_share_one_budget(self):
        with tempfile.TemporaryDirectory() as directory, patch('checks.job_budget', return_value=2):
            runner = Runner(Path(directory), jobs=2)
            with runner.allocation(1):
                with runner.allocation(4) as jobs:
                    self.assertEqual(jobs, 1)
                    self.assertEqual(runner.free, 0)
            self.assertEqual(runner.free, runner.jobs)

    def test_shared_dev_configure_runs_once_and_build_failure_isolated(self):
        with tempfile.TemporaryDirectory() as directory, patch('checks.job_budget', return_value=2):
            runner = Runner(Path(directory))
            original_check = runner.check

            def check(name):
                if name == 'qmlformat':
                    self.assertEqual(runner.require('dev-configure'), Path(directory))
                else:
                    original_check(name)

            with patch.object(runner, 'configure', return_value=Path(directory)) as configure, \
                    patch.object(runner, 'build', side_effect=CheckFailure('error', 'fixture build')), \
                    patch.object(runner, 'check', side_effect=check), contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(runner.execute(['qmlformat', 'build', 'tests']), 1)
            configure.assert_called_once_with('dev')
            self.assertEqual(list(runner.results), ['qmlformat', 'build', 'tests'])
            self.assertEqual(runner.results['qmlformat']['status'], 'passed')
            self.assertEqual(runner.results['build']['status'], 'error')
            self.assertEqual(runner.results['tests']['status'], 'blocked')

    def test_cumulative_checks_are_unique(self):
        for level in range(1, 4):
            names = sum(LEVELS[:level], [])
            with self.subTest(level=level):
                self.assertEqual(len(names), len(set(names)))
                self.assertNotIn('dependencies', names)

    def test_failure_does_not_stop_independent_checks(self):
        with tempfile.TemporaryDirectory() as directory:
            runner = Runner(Path(directory))
            def check(name):
                if name == 'bad':
                    raise CheckFailure('findings', 'fixture', 1)
                if name == 'blocked':
                    raise CheckFailure('blocked', 'prerequisite')
            runner.check = check
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(runner.execute(['bad', 'blocked', 'good']), 1)
            summary = json.loads((Path(directory) / 'summary.json').read_text())
            self.assertEqual(summary['schema_version'], 1)
            self.assertEqual(summary['checks']['good']['status'], 'passed')
            self.assertEqual(summary['checks']['good']['finding_count'], 0)
            self.assertEqual(summary['checks']['bad']['finding_count'], 1)
            self.assertEqual(summary['checks']['blocked']['status'], 'blocked')

    def test_timeout_and_missing_tools_are_errors(self):
        with tempfile.TemporaryDirectory() as directory:
            runner = Runner(Path(directory), timeout=0.01)
            runner.log = io.StringIO()
            with self.assertRaises(CheckFailure) as error:
                runner.run(['python3', '-c', 'import time; time.sleep(10)'])
            self.assertEqual(error.exception.status, 'error')
            with patch('checks.shutil.which', return_value=None):
                with self.assertRaises(CheckFailure) as error:
                    runner.tool('missing-fixture-command')
            self.assertEqual(error.exception.status, 'error')

    def test_scanner_failure_and_interrupt_retain_reports(self):
        with tempfile.TemporaryDirectory() as directory:
            runner = Runner(Path(directory), jobs=1)
            def check(name):
                if name == 'network':
                    runner.run(['python3', '-c', 'raise SystemExit(3)'])
                if name == 'interrupt':
                    raise KeyboardInterrupt
            runner.check = check
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(runner.execute(['network', 'interrupt', 'later']), 1)
            summary = json.loads((Path(directory) / 'summary.json').read_text())
            self.assertFalse(summary['complete'])
            self.assertEqual(summary['checks']['network']['status'], 'error')
            self.assertEqual(summary['checks']['interrupt']['status'], 'error')
            self.assertEqual(summary['checks']['later']['status'], 'blocked')
            self.assertTrue((Path(directory) / 'network.log').exists())

    def test_native_json_excludes_diagnostics(self):
        with tempfile.TemporaryDirectory() as directory:
            runner = Runner(Path(directory))
            runner.log = io.StringIO()
            output = Path(directory) / 'native.json'
            runner.run(['python3', '-c',
                        'import json, sys; print(json.dumps(dict(value=1))); print("warning", file=sys.stderr)'],
                       output=output)
            self.assertEqual(json.loads(output.read_text()), {'value': 1})
            self.assertIn('warning', runner.log.getvalue())

    def test_stripped_library_exception_requires_exact_binary(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            runner = Runner(root)
            runner.log = io.StringIO()
            library = root / 'libQt6Core.so'
            library.write_bytes(b'approved binary')
            policy = root / 'tooling/suppressions'
            policy.mkdir(parents=True)
            (policy / 'valgrind-libraries.json').write_text(json.dumps([{
                'library': str(library),
                'sha256': hashlib.sha256(library.read_bytes()).hexdigest(),
                'suppression': 'pinned.supp', 'reason': 'fixture'
            }]))
            with patch('checks.ROOT', root):
                self.assertEqual(len(runner.valgrind_suppressions()), 2)
                library.write_bytes(b'changed binary')
                self.assertEqual(len(runner.valgrind_suppressions()), 1)

    def test_failed_build_blocks_dependents(self):
        with tempfile.TemporaryDirectory() as directory:
            runner = Runner(Path(directory))
            runner.prepared['dev'] = False
            with self.assertRaises(CheckFailure) as error:
                runner.prepare('dev')
            self.assertEqual(error.exception.status, 'blocked')


if __name__ == '__main__':
    unittest.main()
