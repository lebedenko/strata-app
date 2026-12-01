# Agent Guidelines

## Commit Messages

Always use [Conventional Commits](https://www.conventionalcommits.org/) for git commit messages:

```text
<type>(<optional scope>): <description>
```

- Common types: `feat`, `fix`, `refactor`, `test`, `docs`, `chore`, `build`, `ci`, `perf`, `style`.
- Use an imperative, lowercase description without a trailing period (e.g., `fix(decoder): normalize modifier labels to L_*/R_*`).
- Use `!` after the type/scope (or a `BREAKING CHANGE:` footer) for breaking changes.
