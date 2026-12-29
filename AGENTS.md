# AI Agent Instructions

These instructions apply to every AI coding agent working in this repository. Read `AI_WORK_POLICY.md` and this file before making changes. Also read `CLAUDE.md` for project architecture and subsystem-specific guidance when relevant. `.github/copilot-instructions.md` points Copilot agents to the same binding policy.

## Non-negotiable development environment

1. **This repository only.** All implementation, documentation, configuration, branch, commit, CI, and artifact work must remain in `meilmeilgidaryu-cloud/8850dfx`. Do not modify or publish changes to another repository. External repositories may be inspected read-only only when a dependency or upstream reference must be understood.
2. **GitHub-hosted runners only.** Run builds, compiles, automated tests, packaging, and deliverable production through GitHub Actions on GitHub-hosted runners. Use `windows-2022` by default. Never use a self-hosted runner, even if one appears available; never add a `self-hosted` label and never use `[self-hosted, g1]`.
3. **Windows-only by default.** Routine build, test, and packaging work targets Windows only. Do not run Linux, macOS, Android, or other non-Windows builds or full cross-platform matrices unless the user explicitly requests them or the change directly requires that platform's validation. When an exception is necessary, document why and run only the smallest relevant non-Windows build on a GitHub-hosted runner.
4. **Do not make the user's PC the development/build host.** The user's PC is primarily for final hands-on validation of delivered Windows binaries and device/DAW behavior that CI cannot verify.
5. **Inspect existing workflows and build configuration first.** Reuse the repository's existing CMake configuration, scripts, dependency pins, and cache infrastructure. Do not introduce a parallel build path without a concrete need.
6. **Validate with evidence.** Check the exact Actions run, job, steps, logs, and artifact. Never report a build or package as successful merely because a commit was pushed or a workflow was queued.
7. **Follow repository Git rules.** Follow the branch, approval, and remote restrictions in `CLAUDE.md`. Do not publish private or unreleased device work to a public upstream remote.

See `AI_WORK_POLICY.md` for the complete binding rules on repository confinement, runner selection, Windows-only builds, and aggressive cache reuse.

## Cache-first policy: minimize repeated work everywhere

**Default assumption: an expensive operation should be cached or incrementally reused unless there is a specific correctness or security reason not to do so.** Before running a build or changing CI, inspect the current cache coverage and reuse it. Apply this policy across every relevant workflow and build layer, not only the 88emu workflow.

### Cache the reusable layers

Where applicable to the workflow and platform, actively cache:

- **Package-manager and SDK downloads:** operating-system package downloads, vcpkg/Conan package data, SDK/tool downloads, and other package-manager caches. Prefer supported setup actions' built-in cache options when available.
- **CMake dependency downloads:** CMake `FetchContent`, ExternalProject downloads, vendored dependency archives, and other reproducible third-party download caches. Keep the cache location stable and include dependency manifests/revisions in the key.
- **Git/submodule objects:** avoid repeatedly downloading large submodules when a reliable cache or mirror can be used. Preserve exact pinned gitlink commits; never substitute a moving branch or skip a required submodule to get a cache hit.
- **Compiler results:** use `sccache` or `ccache` for C/C++ compilation where the compiler/toolchain supports it. Wire it through `CMAKE_C_COMPILER_LAUNCHER` and `CMAKE_CXX_COMPILER_LAUNCHER` (or the platform's supported equivalent), and persist the compiler-cache directory between runs. Verify MSVC compatibility before enabling it; do not assume a wrapper works with every toolchain.
- **CMake build trees and incremental outputs:** preserve a stable build directory containing the configured CMake tree, generated build files, object files, precompiled headers, and other safe incremental intermediates. Reuse it for subsequent builds on a compatible runner.
- **Code-generation and asset intermediates:** cache expensive generated files when their full inputs and generator/tool versions can be represented safely in the cache key.
- **Test build products:** reuse compiled test targets and test dependencies. Do not blindly reuse test *results* across changed binaries, source, test data, or environment; test-result caching must be keyed on all relevant inputs and justified.

Use `actions/cache@v4` (or an appropriate setup action with equivalent caching) in GitHub Actions. For multi-platform or matrix workflows, add cache coverage to each relevant job rather than enabling it only for one product workflow.

### Cache-key design and restore strategy

- Use a clear cache namespace and an explicit schema/version salt such as `v1`; bump it when the cache layout or compatibility rules change.
- Include all compatibility dimensions that can change generated objects: `runner.os`, `runner.arch`, compiler/toolchain identity and version, CMake/generator version where relevant, generator, build configuration (Debug/Release), target/product and material CMake options.
- Include hashes of the inputs that govern dependency or build configuration: relevant `CMakeLists.txt` files, `CMakePresets.json`, toolchain files, dependency lock/manifests, and `.gitmodules` / pinned submodule revisions where applicable.
- Prefer a commit-specific primary key so a successful run can save a fresh incremental snapshot, with progressively broader `restore-keys` that still stay within the same OS/architecture/toolchain/configuration family. Do not use a broad fallback that can restore incompatible compiler objects or a different target's CMake cache.
- Remember that GitHub Actions cache entries are immutable. Use a new primary key when inputs advance; use restore prefixes to recover the closest compatible previous cache. For workflows that need more control, use separate restore/save steps and design the save key deliberately.
- Keep cache paths stable across runs (for example, a repository-local `build/` directory and a stable compiler/dependency cache path). Do not change paths unnecessarily between workflow edits.
- Partition caches between platforms, architectures, compilers, generators, configurations, and incompatible product-option sets. Matrix jobs must not overwrite or depend on each other's incompatible state.

### Build-loop rules

- Prefer incremental CMake builds and target-specific builds over rebuilding every product. Use the smallest target set that validates the change; run broader validation when the change affects shared code or release readiness.
- Do not delete the build directory or force a clean rebuild by default. Clean/reconfigure only when a toolchain, generator, ABI, CMake option set, dependency revision, or cache integrity issue makes reuse unsafe.
- When a cache hit is available, preserve and use it. When there is a cache miss, let the job build normally and save a new compatible cache for future runs.
- Cache is an optimization, never a correctness dependency. A cache miss must not break the build; stale or corrupt cache state must be discardable. Keep a clean-build path available for diagnosis and periodic verification.
- Do not cache secrets, credentials, signing keys, user data, or transient authentication files. Do not use caches as a replacement for GitHub Actions artifacts: cache entries accelerate future jobs, while artifacts deliver binaries/logs to the user.
- Avoid caching huge, easily recreated final archives or duplicate copies of the same output when artifact upload is the correct mechanism. Keep cache size and restore time under control; caching something that takes longer to restore than to recreate is not useful.
- Do not weaken submodule pinning, tests, compiler checks, or packaging validation to make a cache hit possible.
- If a cache causes a failure, capture the logs, invalidate or narrow the affected key, and retry. Do not repeatedly rerun the same broken cache state.

### Required CI/cache review before implementation

Before changing code or workflows:

1. Inspect all workflows that can build or test the affected code, not just the first matching workflow.
2. Identify existing cache paths, cache keys, restore prefixes, compiler-cache setup, dependency caches, and build-directory reuse.
3. Identify expensive uncached steps (dependency download, submodule transfer, configure, compilation, code generation, tests, packaging).
4. Reuse existing cache infrastructure and add missing compatible caches where the task touches those workflows. Do not assume that one workflow's cache covers another workflow or matrix job.
5. Keep the cache key tied to the actual configuration and explain any intentionally uncached step (for example, a cheap operation, sensitive material, or an output that should be uploaded as an artifact).
6. After the workflow change, verify that Actions reports a cache hit or miss as expected and that the job still builds correctly. Report cache behavior only when it is visible in logs or job output.



## Path-filtered CI: Windows-first and cache-aware

The routine CI platform is Windows x64 on the GitHub-hosted `windows-2022` runner. Keep the two source-validation workflows focused:

- **General product build** — `.github/workflows/cmake.yml`: Windows x64 only, using the `github-Windows-Ninja` preset, MSVC, and sccache. It covers shared/source changes except `source/ronaldo/88emu/**`.
- **88emu focused build** — `.github/workflows/88emu-windows-x64.yml`: Windows x64 only, using its focused Ninja CMake preset, MSVC and sccache. Its build-tree cache is isolated from the general product build. Run it for 88emu and its real shared dependencies, not unrelated synth changes.
- **Nightly and release workflows** — `.github/workflows/nightly.yml` and `.github/workflows/release.yml`: Windows x64 only by default. Do not add Linux, macOS, Android, or other OS jobs unless a user explicitly requests them or the concrete release/compatibility task requires them.
- The general, nightly, and release workflows share a compatible Windows x64 Ninja build-cache namespace and the MSVC compiler cache. The 88emu workflow has a distinct build-tree cache because it uses a different generator and target configuration.

### Required trigger-filter rules

- Use explicit `paths:` allowlists for both `push` and `pull_request`; keep the two lists synchronized.
- Documentation-only edits must not start compiler/build/package jobs. This includes Markdown documentation, `README.md`, `AGENTS.md`, `AI_WORK_POLICY.md`, `CLAUDE.md`, Copilot instructions, and content under `doc/**`, unless a documented generator/build dependency makes a particular file a real build input.
- Keep the 88emu player guide out of compile triggers. A documentation change to `doc/readme/88emuPlayer.md` alone does not require a binary rebuild.
- A change to workflow/build configuration files may trigger the workflow it configures so that CI changes are validated. Source changes should trigger only workflows whose products depend on those source paths.
- Do not use a broad `source/**` allowlist in a product-specific workflow unless the product genuinely depends on every source subtree. List the product's own source plus its shared dependencies explicitly.
- When adding or moving a source dependency, update the relevant workflow path filters in the same change. Base the filter on the actual CMake target/library dependency graph, not convenience.
- Keep `workflow_dispatch` for intentional manual validation. A manual dispatch does not override the default Windows-only rule.
- Path filters prevent irrelevant jobs from starting; compatible CMake and compiler caches shorten the jobs that legitimately run. Do not use caching as a substitute for correct workflow selection.

## Expected completion report

For repository changes, summarize the commit and changed paths, then link the relevant GitHub Actions run. State whether the runner completed checkout, configuration, compilation, tests, packaging, and artifact upload. Mention cache hits/misses only when verified. Link the actual artifact when available; do not substitute an older artifact for a build that has not produced one.

For changes limited to documentation, state that explicitly and do not claim that a compilation or application test was performed.
