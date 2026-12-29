# Repository instructions for GitHub Copilot

Before planning or editing anything, read and follow:

1. `/AI_WORK_POLICY.md` — mandatory repository-wide operating policy.
2. `/AGENTS.md` — shared coding-agent and CI/cache instructions.
3. `/CLAUDE.md` — architecture and subsystem-specific implementation guidance where relevant.

The non-negotiable rules are:

- Work only in `meilmeilgidaryu-cloud/8850dfx`. Do not modify or publish changes in another repository.
- Use GitHub-hosted Actions runners only. Default to `windows-2022`. Never use self-hosted runners or a `self-hosted` label; `[self-hosted, g1]` is forbidden.
- Build, test, and package Windows targets only by default. Build another OS only when the user explicitly requests it or the concrete task requires validation for that OS. Keep any exception to the minimum required scope.
- Reuse caches aggressively before installing or downloading anything. Preserve compatible incremental build trees; avoid unnecessary clean builds, full rebuilds, repeated dependency installation, and irrelevant test/build targets.
- Do not use the user's PC as the routine build host. Use it only for final validation that cannot be performed in CI.
- Report only builds, tests, cache hits, and artifacts that are verified in the corresponding GitHub Actions run.

If any task-level approach conflicts with these repository rules, follow the repository rules and explain the constraint.
