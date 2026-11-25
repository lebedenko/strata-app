"""Resolve the CPU budget for repository tooling."""
import os
from pathlib import Path


def available_cpus():
    try:
        count = len(os.sched_getaffinity(0))
    except (AttributeError, OSError):
        count = os.cpu_count() or 1
    try:
        for entry in Path('/proc/self/cgroup').read_text().splitlines():
            _, controllers, group = entry.split(':', 2)
            if controllers and 'cpu' not in controllers.split(','):
                continue
            roots = ('/sys/fs/cgroup',) if not controllers else (
                '/sys/fs/cgroup/cpu', '/sys/fs/cgroup/cpu,cpuacct')
            for mount in map(Path, roots):
                current = mount / group.lstrip('/')
                for directory in (current, *current.parents):
                    if directory != mount and mount not in directory.parents:
                        break
                    try:
                        if controllers:
                            quota = (directory / 'cpu.cfs_quota_us').read_text()
                            period = (directory / 'cpu.cfs_period_us').read_text()
                        else:
                            quota, period = (directory / 'cpu.max').read_text().split()
                        if quota != 'max' and int(quota) > 0:
                            count = min(count, max(1, int(quota) // int(period)))
                    except (OSError, ValueError, ZeroDivisionError):
                        continue
    except (OSError, ValueError):
        pass
    return max(1, count)


def job_budget(override=None):
    host = available_cpus()
    value = int(override if override is not None else os.environ.get('CHECK_JOBS', host))
    if value < 1:
        raise ValueError('jobs must be positive')
    return min(host, value)


if __name__ == '__main__':
    try:
        print(job_budget())
    except ValueError as error:
        raise SystemExit(str(error)) from None
