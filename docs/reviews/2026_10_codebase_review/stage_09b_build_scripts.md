# Stage 09b: build, CI, scripts, hooks and ignore files

Coordinator note (review session, 2026-12-18): the one P1 finding (S09b-001) was re-checked. Its mechanism is confirmed; the review session rates it P2 (see the note there). Open question 7 is settled and needs no answer from the owner: the latest CI run on a code change (`01f5aba`, 2026-10-29) passed on Ubuntu for the core, the R binding and the Python binding, so the shared library links there as the build file stands.

Model / effort: Haiku 5.5, medium   Commit: cd45c04   Files reviewed: 24 files, about 2,260 lines
Not read: nothing in the slice. The owner's rule files and the prepared checks in
`/private/tmp/claude-501/s/655019594056/scratchpad/stage9/` were used as leads. Every
finding below was checked against `$S9/src` (the same commit). No command from the
repository was run. The `python/pyproject.toml`, `python/MANIFEST.in`, `r/DESCRIPTION`
and `r/.Rbuildignore` files were read in full. The R and Python packages were not
re-reviewed beyond the calls the packaging files depend on.

## Summary

- 24 findings: 1 P1, 7 P2, 16 P3. No P0 (the stage does not use P0).
- The P1 (S09b-001) is the `pre-push` hook. Each push of an `r/` or `python/` commit runs
  `git restore` and `git clean` on `r/docs` and `docs/site`. Those folders are not in
  `.gitignore`, so uncommitted files in them are deleted. The reach is narrow and the
  trigger has not been run; it is rated plausible.
- The gates say "passed" when they skipped steps: `scripts/check-all.sh` prints
  "All checks passed. Safe to push." after skipping pkgdown or mkdocs (S09b-002).
- CI and the local gates differ in three ways: CI does not run the Python or R jobs for
  docs-only changes (S09b-003), no gate uses warning flags or sanitizers (S09b-005), and
  no gate regenerates the saved R help pages (S09b-007).
- The naming rule in `.cursor/rules/File-Naming-Conventions.mdc` holds for every tracked
  C++ header, C++ source, C++ test and shell script outside `docs/`. No violation.
- Decided work (Q1, Q11, Q17) was not re-reported. Two Q11 items are not yet
  implemented in `scripts/check-all.sh`; they are listed as known, not as findings.

## Contracts this layer provides

These are what Stage 11 may rely on.

- `CMakeLists.txt` builds and registers all 36 files in `tests/unit/` (36 `add_executable`
  and 36 `add_test` lines). The benchmark label is set on two tests (lines 126-127).
- All 11 tracked shell scripts parse with `bash -n` and are mode 755 (`bash_n.txt`).
- Every header and source file named in the `socialchoicelab_core` target
  (`CMakeLists.txt:49-59`) exists, as do `include/scs_api.h` and `src/c_api/scs_api.cpp`.
- The C++ format check, build, `ctest -LE benchmark` and strict cpplint run the same
  commands in `ci.yml` (lines 85-99) and in `scripts/check-all.sh` (lines 44-72). Both
  build Release.
- `scripts/setup-build.sh` installs `.git/hooks/pre-push` as a copy of
  `scripts/pre-push.sh` and replaces it when the two differ (lines 147-152). It does not
  install `pre-commit`; that is manual, as `CONTRIBUTING.md:32-33` says.
- The version in `CMakeLists.txt:2` is 0.1.0. The Python and R packages are 0.3.0
  (`python/pyproject.toml:7`, `r/DESCRIPTION:4`). This is Q11's known mismatch.

## CI and local checks compared

| Check | `ci.yml` | Local script | Difference |
|---|---|---|---|
| Format (clang-format 21 in CI) | Core job, lines 85-88, all OSs | `check-all.sh` 44-47; `pre-commit.sh` 18-26 | Local uses whatever `clang-format` is on PATH; no version check (S09b-021) |
| C++ build | Core job, 90-93, Release | `check-all.sh` 53-56, Release | Same. No Debug or warnings build anywhere (S09b-005) |
| C++ tests | Core job, 95-96 | `check-all.sh` 62-64 | Same command |
| Sanitizers | none | none | None exists (S09b-005) |
| Strict cpplint | Core job, 98-99 | `check-all.sh` 70-72 | Same command |
| Python tests | 195-198, after `pip install ./python[dev,docs]` | `check-bindings.sh` 145, `PYTHONPATH=python/src` | Different import path (S09b-024) |
| R check | 153-156, `devtools::check(error_on='error', vignettes=FALSE)` | `check-bindings.sh` 111-115, `R CMD check` with `_R_CHECK_FORCE_SUGGESTS_=false` | Different command and options (S09b-024) |
| R pkgdown | 158-161 | `check-all.sh` 86-95 | Local skips with a message and still passes (S09b-002) |
| mkdocs --strict | 200-203, pinned tool versions | `check-all.sh` 101-116 | Local tool versions not pinned; local skips and still passes (S09b-002) |
| App tests | not run | not run | Known, S08-001 |
| clang-tidy | not run | `end-of-milestone.sh` 41-63, advisory with prompts | Not a gate |
| Roxygen / help pages | `roxygen2` installed (line 149), never run | not run | No gate compares `r/man` (S09b-007) |

## Findings

### S09b-001 [P1, plausible] Pre-push hook deletes uncommitted files under `r/docs` and `docs/site`
- **Where:** `scripts/pre-push.sh:30` (trigger), `:44` (runs `check-all.sh`), `:58` and
  `:59` (the restore and clean). `.gitignore` has no `docs/site` or `r/docs` rule; those
  two rules are in `.cursorignore:2-3` only.
- **What:** After a successful check, the hook runs `git restore r/docs docs/site`, which
  reverts tracked files in those folders to the index, and `git clean -fdq -- r/docs
  docs/site`, which removes untracked files there. The `git clean` removes files because
  the folders are not ignored by git.
- **Failure scenario:** The user puts a new file (for example `docs/site/notes.html`, or an
  image in `r/docs/`) in one of those folders, does not commit it, and then pushes a
  commit that touches `r/` or `python/`. Step by step: line 30 matches `r/` or `python/`;
  line 44 runs `check-all.sh`; line 59 deletes the untracked file. The push then goes
  through with no warning. Edits to tracked files there are also reverted at line 58.
  The reach is narrow (only files in these two generated folders). Not run.
- **Suggested fix:** Stop the hook from deleting work. Either restore only the paths the
  build wrote, or refuse to push when these folders have uncommitted changes and say so.
  Drop the `git clean` line, which cannot do what its comment says while the folders are
  not ignored.
- **Also affects:** `scripts/check-all.sh` (rewrites both folders, lines 86-116); the
  check-before-push skill (`.cursor/skills/check-before-push/SKILL.md:32`), which describes
  the restore as harmless.
- **Coordinator note (review session, 2026-12-18):** the mechanism is confirmed, and the review session rates the harm lower than P1. Checked in a throwaway scratch repository (`/private/tmp/claude-501/s/655019594056/scratchpad/stage9/recheck/prepush_demo`): after lines 58 and 59, an unstaged edit to a tracked file under `r/docs` is reverted and untracked files under `r/docs` and `docs/site` are deleted; a staged change is kept. The installed hook (`.git/hooks/pre-push`) is identical to `scripts/pre-push.sh`. Three things limit the harm. (1) The lines run only after `check-all.sh` has just rebuilt both folders, so any earlier content of those files was already overwritten by the rebuild. (2) Both folders hold generated output only, which the same script can produce again. (3) The script's own comment (lines 51 to 55) describes this behaviour and says how to save regenerated pages. What can be lost for good is a file placed in those two folders by hand. For Stage 10 and Stage 11: treat as P2 (a check that silently discards files), unless the owner keeps hand-made files there.

### S09b-002 [P2, confirmed] `check-all.sh` prints "All checks passed" after skipping two checks
- **Where:** `scripts/check-all.sh:87-95` (Rscript missing: prints "skipping pkgdown build"
  and continues), `:103-116` (mkdocs missing: prints "skipping" and continues), `:122-125`
  (prints "All checks passed. Safe to push.").
- **What:** Two of the seven steps can be skipped, and the script still prints the success
  banner. The skip message is printed above the banner, but the banner is what a reader
  remembers.
- **Failure scenario:** On a machine without mkdocs, `check-all.sh` exits 0 with the
  success banner. The pre-push hook (`pre-push.sh:44-49`) accepts the exit code and the
  push goes through. The mkdocs error then appears only in CI (`ci.yml:200-203`). The
  skill says "Run all seven steps" (`SKILL.md:29`), which the script does not do.
- **Suggested fix:** Count skipped steps. Print "Passed, with N steps skipped: ..." instead
  of "All checks passed", and exit non-zero when `--strict` or an environment variable is
  set. Owner decision: see Open question 1.
- **Also affects:** `.cursor/skills/check-before-push/SKILL.md:29-30`.

### S09b-003 [P2, confirmed] CI path filter does not start the docs builds for docs-only changes
- **Where:** `.github/workflows/ci.yml:10-23` (push) and `:24-36` (pull request). The filters
  list `include/**`, `src/**`, `tests/**`, `CMakeLists.txt`, `.clang-format`,
  `.clang-tidy`, `.github/workflows/**`, `lint.sh`, `r/**` and `python/**`.
- **What:** `docs/**`, `docs/mkdocs.yml`, `scripts/**` and `app/**` are not listed.
- **Failure scenario:** A pull request that changes only `docs/mkdocs.yml` or a page under
  `docs/python/api/` does not start CI. The `mkdocs build --strict` step (lines 200-203)
  never runs, so a broken reference reaches `main`. A change to `scripts/check-all.sh`
  alone also starts no job, so a broken script is not tested by CI.
- **Suggested fix:** Add `docs/**`, `scripts/**`, `app/**` (if the app tests join CI, see
  S08-001) to both filters.
- **Also affects:** `docs/mkdocs.yml`; `scripts/check-all.sh`.

### S09b-004 [P2, plausible] Format gates compare the working tree with the index, so unrelated edits block commits
- **Where:** `scripts/pre-commit.sh:18-26` (runs `./lint.sh format` on `include/`, `src/`
  and `tests/unit/`, then `git diff --exit-code`); `scripts/check-all.sh:44-47` (same
  comparison); `ci.yml:85-88` (CI is unaffected because CI checks out a clean tree).
- **What:** `lint.sh format` rewrites every file in those folders, including files with
  unstaged edits the user has not staged. The `git diff` then fails on any unstaged change
  in those folders, whether or not clang-format changed it. The message at lines 21-25 says
  "Code was reformatted" and tells the user to run `git add include/ src/ tests/unit/`.
- **Failure scenario:** The user has half-finished, unstaged edits in `include/foo.h` and
  stages only `docs/x.md`. The hook formats the working tree, `git diff` shows the user's
  own unstaged edit, the commit is blocked, and the message tells the user to stage the
  whole folder. That stages the unfinished work. `check-all.sh` fails the same way with
  "run './lint.sh format', commit the changes", although formatting changed nothing.
- **Suggested fix:** Compare with `git diff --exit-code` on the files the commit contains
  (or use `git stash --keep-index` around the format), and name the files that changed.
- **Also affects:** `docs/development/DEVELOPMENT.md:180-181` and `CONTRIBUTING.md:32-33`
  (the install steps). The pre-commit hook also needs `cpplint` (`lint.sh:56-64`), but the
  hook checks only for `clang-format` (`pre-commit.sh:13-16`).

### S09b-005 [P2, confirmed] No gate builds with warnings or sanitizers
- **Where:** `CMakeLists.txt:68-71` (Debug adds `-g -O0 -Wall -Wextra`; Release adds only
  `-O3 -DNDEBUG`). `CMakeLists.txt:14` (Release is the default). Every gate builds Release:
  `ci.yml:92`, `scripts/check-all.sh:54`, `scripts/setup-build.sh:12` and `:22`. A search of
  `CMakeLists.txt`, `lint.sh`, `scripts/`, `.github/` and `.cursor/` finds no `sanitize`
  option or job, no `-Werror`, and no Debug build.
- **What:** Warnings are enabled only in Debug, and no script or workflow builds Debug.
  No sanitizer runs anywhere.
- **Failure scenario:** A change adds an uninitialized read or a signed/unsigned warning
  in a voting-rule file. The Release build compiles it silently, every gate passes, and
  the warning is never seen. Nothing in the repository would show a memory error that a
  sanitizer finds.
- **Suggested fix:** Add a Debug job (or a warning-flag job) to `ci.yml`, and consider a
  sanitizer job. Owner decision: Open question 2 and 3.
- **Also affects:** `docs/development/DEVELOPMENT.md:86-90` describes lint only.

### S09b-006 [P2, plausible] `r/DESCRIPTION` does not declare the base packages the R code calls
- **Where:** `r/DESCRIPTION:15-18` (Imports: R6, htmlwidgets, jsonlite only). Calls:
  `r/R/competition_canvas.R:190` (`stats::median`), `r/R/competition_canvas.R:796`
  (`utils::packageVersion`), `r/R/spatial_voting_canvas.R:592` (`tools::file_ext`).
- **What:** `stats`, `utils` and `tools` are called with `::` but are not in `Imports`.
- **Failure scenario:** `R CMD check` (run by `check-bindings.sh:111-115`) reports a
  warning about `::` imports that are not declared, for each of these packages. CI
  (`ci.yml:156`) uses `error_on='error'`, so the warning does not fail CI. The package
  therefore passes both gates with a check warning that a CRAN submission would reject.
- **Suggested fix:** Add `stats`, `utils` and `tools` to `Imports:` in `r/DESCRIPTION`.
- **Also affects:** Check the lines against the R sources before editing, since this was
  read from the saved copy only.

### S09b-007 [P2, plausible] Nothing regenerates or compares the saved R help pages
- **Where:** `ci.yml:143-151` installs `roxygen2` but no step runs `roxygenise` or compares
  `r/man`. `ci.yml:153-156` runs `devtools::check`, which does not regenerate
  documentation. `scripts/check-bindings.sh:111-115` runs `R CMD check` only.
- **What:** The saved help pages in `r/man/` can drift from the roxygen comments, and no
  gate reports it. The prepared check `roxygen_diff.txt` (99 lines of difference) shows
  that drift exists now.
- **Failure scenario:** A change to a roxygen block in `r/R/` is not reflected in
  `r/man/*.Rd`. CI passes. A user reading `?function_name` sees the old text. The
  `r/NAMESPACE` order (S05a-021) has the same gap.
- **Suggested fix:** Add a CI step: `Rscript -e "roxygen2::roxygenise('r')"`, then
  `git diff --exit-code -- r/man r/NAMESPACE`.
- **Also affects:** the per-page findings are in slice 9d.

### S09b-008 [P3, confirmed] Heart build targets remain (to be removed) (Decision: Q1)
- **Where:** `CMakeLists.txt:186-189` (`test_heart` executable and `HeartTest`) and
  `CMakeLists.txt:354-359` (`dump_heart`, built only when `scratch/dump_heart.cpp` exists).
- **What:** Q1 removes `heart.h` and `test_heart.cpp`. Q1's "Implies" list does not name
  these two CMake targets, so they are an additional instance.
- **Failure scenario:** Deleting `tests/unit/test_heart.cpp` as Q1 directs makes the
  configure step fail on `CMakeLists.txt:186` (missing source). The CMake entry must go
  with the file.
- **Suggested fix:** Remove both targets with the Q1 change.
- **Also affects:** `docs/development/*` (9c and 9d handle the docs).

### S09b-009 [P3, confirmed] Install rules omit the C API library and header
- **Where:** `CMakeLists.txt:373-383`. Only `socialchoicelab_core` and the headers under
  `include/socialchoicelab` are installed. `scs_api` (line 326) and `include/scs_api.h`
  (line 327) are not. The INTERFACE targets (geometry, aggregation, competition) are not in
  any export set.
- **What:** `cmake --install` produces a tree that cannot build the R or Python bindings,
  and no downstream `find_package` can use the libraries.
- **Failure scenario:** A user runs `cmake --install build` and points `SCS_LIB_PATH` at
  the install prefix. `libscs_api` is not there.
- **Suggested fix:** Install `scs_api` and `include/scs_api.h`, or state in the README that
  install is not supported. Owner decision.

### S09b-010 [P3, confirmed] `.clang-tidy` says `pre-commit` runs clang-tidy; it does not
- **Where:** `.clang-tidy:2` ("Used by end-of-milestone.sh and optionally by pre-commit").
  `scripts/pre-commit.sh` has no clang-tidy call. Only `scripts/end-of-milestone.sh:41-63`
  uses it.
- **Failure scenario:** A reader enables clang-tidy in the hook expecting it to run.
- **Suggested fix:** Change the comment to name `end-of-milestone.sh` only.

### S09b-011 [P3, confirmed] Check skill says only `check-all.sh` builds the doc sites
- **Where:** `.cursor/skills/check-before-push/SKILL.md:31` ("This script also builds the two
  doc sites"). `ci.yml:158-161` (pkgdown) and `:200-203` (mkdocs) build the same two sites.
- **Failure scenario:** A reader thinks the docs are checked only locally and skips
  reading CI for them.
- **Suggested fix:** Say that CI and the script both build both sites, and that the script
  skips them when a tool is missing (S09b-002).

### S09b-012 [P3, plausible] `python/MANIFEST.in` has no effect under the hatchling backend
- **Where:** `python/MANIFEST.in:1`. `python/pyproject.toml:2-3` selects `hatchling`, and
  `:30-34` configure the wheel content.
- **What:** `MANIFEST.in` is read by setuptools only. The scenario JSON is included by the
  `artifacts` line in `pyproject.toml:34`.
- **Failure scenario:** A reader edits `MANIFEST.in` to add a file, and the sdist and wheel
  do not change.
- **Suggested fix:** Delete `MANIFEST.in`, or confirm with the hatchling documentation that
  sdist content is set elsewhere and move the entry there. Not checked online (no network).

### S09b-013 [P3, plausible] `r/.Rbuildignore` does not exclude `r/docs` or the top-level demo scripts
- **Where:** `r/.Rbuildignore:1-7` excludes `devScript_MAIN.R`, `TestScript_11_Tovey.R`,
  `.Rproj`, `_pkgdown.yml`, `doc` and `tmp`. It does not exclude `docs` (`r/docs/`, 226
  tracked files, 3,992 KB, listed in `$S9/sizes.txt`), or the nine other top-level demo
  scripts (`r/canvas_load_demo.R`, `r/competition_*.R`, `r/compound_api_*.R`,
  `r/static_scenarios_demo.R`, `r/utility_surface_demo.R`). The vignette source is in
  `r/doc/` (excluded), but `r/DESCRIPTION:23` declares `VignetteBuilder: knitr`, and no
  `r/vignettes/` folder exists, which is where R looks for vignette sources.
- **Failure scenario:** `R CMD build` puts the website and the demo scripts into the source
  tarball. `R CMD check` reports non-standard top-level files, and the vignette is not
  rebuilt from source.
- **Suggested fix:** Add `^docs$` and the demo-script patterns to `.Rbuildignore`. Decide
  whether the vignette moves to `r/vignettes/`. Owner decision for the layout.

### S09b-014 [P3, confirmed] GTest version in the developer guide does not match the pinned version
- **Where:** `docs/development/DEVELOPMENT.md:169` ("Dependencies (GTest 1.14, Eigen 3.4 ...)").
  `CMakeLists.txt:24` pins `GIT_TAG v1.17.0`.
- **Failure scenario:** A developer who installs GTest 1.14 locally expects the tests to
  match CI, which uses 1.17.0. No local test uses an installed GTest, because CMake fetches
  it (`CMakeLists.txt:21-25`), so the statement is misleading rather than broken.
- **Suggested fix:** Change the number to 1.17.0 or remove the version from the sentence.

### S09b-015 [P3, confirmed] `.gitignore` has a misplaced entry, a duplicate and a stray comment
- **Where:** `.gitignore:111` (heading "Node.js"), `:116` (`.github_token` sits under that
  heading); `:55` and `:127` (`docs/.texpadtmp/` listed twice); `:133` (`# CI test trigger`
  with nothing after it); `:62` (`debug/`, which exists on disk and is empty).
- **What:** Cosmetic, but the `.github_token` rule is the security-relevant one and is hard
  to find under the wrong heading.
- **Suggested fix:** Move `.github_token` under a "Secrets" heading, delete the duplicate and
  the stray comment.

### S09b-016 [P3, confirmed] `*.json` ignore rule keeps `.cursor/hooks.json` out of git
- **Where:** `.gitignore:85` (`*.json`), with exceptions only for the scenario files
  (`:86-87`). `ignored_on_disk.txt` lists `.cursor/hooks.json`. `DEVELOPMENT.md:12` says
  the file "stays off git because `.gitignore` ignores `*.json`" and says not to copy the
  model advisor into `~/.cursor/hooks/`.
- **What:** The two hook scripts (`.cursor/hooks/model-advisor.sh`,
  `.cursor/hooks/session-init.sh`) are tracked, but the file that registers them is not.
  A fresh clone has scripts that nothing runs. `DEVELOPMENT.md:12` presents this as
  intended, but it is a side effect of the broad rule, and any new JSON config file is
  silently ignored too.
- **Suggested fix:** Either add `!.cursor/hooks.json` and track it, or delete the two
  scripts if the hooks are not wanted. Owner decision (Open question 5).

### S09b-017 [P3, plausible] Gates rewrite tracked generated docs; `end-of-session` then commits them
- **Where:** `scripts/check-all.sh:86-95` and `:101-116` rewrite `r/docs` and `docs/site`
  (both tracked, not ignored). The rewrite stays in the working tree unless `pre-push.sh`
  restores it (`:58`). `scripts/end-of-session.sh:43` runs `git add -A`, and `:73` pushes.
- **Failure scenario:** The user runs `check-all.sh` by hand and then ends the session. The
  regenerated site files are staged and committed with the session's work. `end-of-session`
  also pushes without running `check-all.sh`.
- **Suggested fix:** Have `check-all.sh` restore the generated folders when it finishes, or
  have `end-of-session.sh` stage named paths only. Owner decision (Open question 4).

### S09b-018 [P3, confirmed] `model-advisor.sh` logs the start of every prompt to a file
- **Where:** `.cursor/hooks/model-advisor.sh:96-103` writes, for every prompt, the first 20
  characters to `~/.cursor/hooks/model-advisor.log`. No document in the repository mentions
  this log.
- **Failure scenario:** A user with a sensitive prompt starting with a secret keeps the
  first 20 characters on disk in a file they did not know about.
- **Suggested fix:** Document the log, or remove the snippet from the log line.

### S09b-019 [P3, plausible] `setup-build.sh` installs into whichever `pip3` is first on PATH
- **Where:** `scripts/setup-build.sh:122-123`, `set -euo pipefail` at line 17.
- **What:** The script does not check for a virtual environment. On an interpreter that
  refuses system-wide installs (PEP 668), `pip3 install` fails, `set -e` stops the script,
  and step 5 (installing the pre-push hook, lines 140-153) never runs.
- **Suggested fix:** Create or use `.venv` (which `.gitignore:99` already ignores) before
  installing, or report the failure and continue to step 5.

### S09b-020 [P3, confirmed] `end-of-milestone.sh` exports a token that nothing uses
- **Where:** `scripts/end-of-milestone.sh:92-94` (exports `GITHUB_TOKEN` from
  `.github_token`), `:84` (`end-of-session.sh` already pushed), `:95` (`git push origin`).
  Nothing in the script calls `gh` or a credential helper that reads the variable.
- **What:** The export runs after the commit is pushed and has no effect on `git push`.
- **Suggested fix:** Delete lines 92-94, or call the export before line 84 if it is needed.

### S09b-021 [P3, confirmed] CI versions are floating; the clang-format version is checked nowhere locally
- **Where:** `ci.yml:76` and `:83` (`cpplint` unpinned); action references at `:52`, `:55`,
  `:62`, `:102`, `:128`, `:139`, `:144`, `:180`, `:189` use floating major tags
  (`@v4`, `@v2`, `@v5`). `mkdocs` and its plugins are pinned (`:202`). `DEVELOPMENT.md:186-191`
  says CI uses clang-format 21.
- **What:** A new cpplint or action release can change CI results without a commit. Local
  gates use whatever `clang-format` is on PATH (`lint.sh:56-59`), so a different version can
  pass locally and fail in CI.
- **Suggested fix:** Pin `cpplint`, and pin the actions to a commit SHA or a full version.
  Make `check-all.sh` check that `clang-format --version` reports 21.

### S09b-022 [P3, confirmed] The `lint` target cannot fail unless `--strict` is passed (documented)
- **Where:** `lint.sh:110` (`cpplint ... || true` when not strict). `CMakeLists.txt:367-371`
  (the `lint` target runs `lint.sh lint`, labelled "permissive" at line 370).
- **What:** `cmake --build build --target lint` always exits 0. `DEVELOPMENT.md:86-90`
  describes this, so it is documented.
- **Suggested fix:** None required. If a non-failing lint is not wanted, drop the `lint` target
  or pass `--strict`.

### S09b-023 [P3, plausible] `check-all.sh` does not handle a `build/` created on another machine
- **Where:** `scripts/check-all.sh:54` (`cmake -B build`) against `scripts/setup-build.sh:43-60`
  (which deletes and reconfigures a `build/` whose cache points to another path).
- **Failure scenario:** After the repository is moved (the owner works in Dropbox), `check-all.sh`
  fails at step 2 with a CMake cache error. `DEVELOPMENT.md:41` says `setup-build.sh` fixes
  this, which the user must know to run first.
- **Suggested fix:** Call the same reconfigure logic from `check-all.sh`, or name the fix in
  its failure message.

### S09b-024 [P3, plausible] Local and CI R and Python test commands differ
- **Where:** R: `ci.yml:156` (`devtools::check(error_on='error', vignettes=FALSE)`) against
  `scripts/check-bindings.sh:111-115` (`R CMD build` then `R CMD check` with
  `_R_CHECK_FORCE_SUGGESTS_=false`). Python: `ci.yml:195-198` installs the package and runs
  pytest against it; `check-bindings.sh:145` runs pytest with `PYTHONPATH=python/src`.
- **What:** A test that imports an installed-only file, or an R check that differs in
  suggested-package handling, can pass locally and fail in CI, or the reverse. The two gates
  were not made to run the same command.
- **Suggested fix:** Use one command per binding in both places. Owner decision (Open
  question 8).

## Open questions

1. **Skipped steps.** When `Rscript` or `mkdocs` is missing, should `check-all.sh` fail, or
   should it print "passed, with steps skipped" and exit 0? Option A: fail, so the pre-push
   hook blocks the push until the tool is installed. Option B: keep exit 0, and change the
   banner. Both are reasonable; the choice is yours (S09b-002).
2. **Warning build.** Should a Debug build with `-Wall -Wextra` run in CI? Option A: add a
   job. Option B: add `-Wall -Wextra` to Release too. Choice is yours (S09b-005).
3. **Sanitizers.** None is run anywhere. Should a sanitizer job be added? It would be a new
   CI job with a longer run; I did not judge whether that cost is wanted (S09b-005).
4. **Generated sites.** `r/docs` (226 tracked files, 3,992 KB) and `docs/site` (61 files,
   3,800 KB) are tracked, and `.cursorignore:2-3` says they are generated. Should they stay
   tracked? Keeping them means each build rewrites them and the pre-push hook must restore
   them (S09b-001, S09b-017). This decision belongs with slice 9d.
5. **`.cursor/hooks.json`.** Keep it off git (as `DEVELOPMENT.md:12` says), or track it with
   an exception, or delete the two hook scripts? (S09b-016.)
6. **Pre-push hook.** Should the hook keep the restore and clean behaviour? Option A: keep
   it and warn before deleting. Option B: remove the restore and clean, and let the user
   discard the generated changes by hand (S09b-001).
7. **Position-independent code.** `CMakeLists.txt` never sets `POSITION_INDEPENDENT_CODE`.
   `socialchoicelab_core` is a static library (line 49, no `SHARED`), and `scs_api` is a
   shared library (line 326) that links it (line 336). On Linux this can fail to link if the
   objects are not position independent. CI builds `libscs_api.so` on Ubuntu, so a green
   run settles it; I could not check the CI results (no network). Please check the latest
   Ubuntu job.
8. **R and Python gates.** Should the local R and Python checks run the same command as CI
   (S09b-024)? Choice is yours.
9. **Git ignore for `docs/site/search/`.** `ignored_on_disk.txt` lists `docs/site/search/` as
   ignored, but no rule in `.gitignore` or `.cursorignore` matches it. The cause may be a
   global excludes file on the Mac. I did not check; it does not change any finding.

## Out-of-slice notes

- `docs/development/DEVELOPMENT.md:12` (hooks, S09b-016) and `:169` (GTest, S09b-014) belong
  to slice 9c for the text; the build-side facts are here.
- `scripts/end-of-session.sh:5, 33-36` and `scripts/end-of-milestone.sh:74-78`: known (Q16
  and Q17). The `roadmap.md` spelling in `end-of-milestone.sh:74-78` is the Q17 rename.
- `python/pyproject.toml:38` and `norecursedirs = ["old_codebases"]`: a config entry for a
  folder that should not be read. Not read; not a finding.
- The R demo scripts and the notebook copies are slice 9d (`roxygen_diff.txt`, `dup_assets.txt`).
- The app tests missing from CI are S08-001 (known).
- `CMakeLists.txt:61` says "(Item 34)" without saying what the item is; this refers to
  an earlier review list that is not in the repository. Stylistic, not reported.

## Prepared checks

- `tracked_files.txt`: naming rule checked for every tracked `.h`, `.cpp` and `.sh` outside
  `docs/`. No violation found, so no finding. Also used to confirm `LICENSE` exists and that
  `r/tests/` (20 files) and `r/doc/` exist. The vignette layout is S09b-013.
- `ignored_but_tracked.txt`: only `tmp/.gitkeep`. Dismissed: a tracked file keeps its folder
  present in a clone, and the rule is correct.
- `ignored_on_disk.txt`: `.cursor/hooks.json` becomes S09b-016. `.env` and `.github_token`
  are listed by name only; they were not read. `build17/` is known (Stage 0). `src/preference/`
  and `src/simulation/` hold only `.DS_Store`; `tools/` and `debug/` are empty; `temp/` holds
  one ignored file. Dismissed: local leftovers with no effect on the repository.
  `docs/site/search/` becomes Open question 9.
- `bash_n.txt`: all 11 scripts parse, all mode 755. Dismissed as a defect (contract above).
- `cmake_tests_vs_files.txt`: all 36 files are built and registered. Contract above. The Heart
  targets are S09b-008.
- `sizes.txt`: `r/docs` and `docs/site` sizes used in Open question 4 and S09b-013.
- `names_git_vs_mac.txt`: `Git_Reference.md` and `PROJECT_LOG.md`. Decided (Q17); not reported.
- `dup_assets.txt`: not in this slice (9d).

## Leads checked

- What CI runs against local scripts (table above) → S09b-002, S09b-003, S09b-005,
  S09b-007, S09b-024. The `ci.yml` checks are in the table.
- Each script, line by line: `lint.sh` (format pipeline, `|| true`) → S09b-022; `check-all.sh`
  → S09b-002, S09b-023; `check-bindings.sh` (quoting, exit codes, `rm -rf` on a fixed name at
  line 119) → no defect; `check-setup.sh` → no defect; `pre-commit.sh` → S09b-004;
  `pre-push.sh` → S09b-001; `end-of-session.sh` → S09b-017 (`git add -A`); `end-of-milestone.sh`
  → S09b-020 (token export); `setup-build.sh` → S09b-019.
- Hooks: `pre-commit` is installed by hand (`CONTRIBUTING.md:32-33`, `DEVELOPMENT.md:180-181`);
  `pre-push` is copied by `setup-build.sh` (lines 140-153). A fresh clone gets `pre-push` only
  after setup. Dismissed as a defect; the docs say so.
- `.cursor/hooks.json` in a fresh clone → S09b-016.
- Scripts that expect a status update every session (Q16): `end-of-session.sh` is known.
  `end-of-milestone.sh:74-78` prompts for a roadmap check at each milestone, not each session,
  and is a Q17 spelling. No other script, hook or skill expects a per-session update. Dismissed.
- `CMakeLists.txt`: options and defaults (Release default, `:13-15`) → S09b-005. Network fetch
  at configure time (`:21-40`): googletest and Eigen are pinned to tags (`:24`, `:37`); CGAL is
  a system install (`:46`). Test targets built and not registered, or the reverse: none (36 and
  36). Two scratch targets: `dump_winset` (not Heart) and `dump_heart` (S09b-008). Flags by build
  type → S09b-005. Install rules → S09b-009. `scs_api` without tests: `scs_api` links only
  core and geometry (`:336`), not the test targets; the Dockerfile question is S08-001.
- `ci.yml`: action versions and cpplint → S09b-021; operating systems (Ubuntu and macOS) and
  compiler (default for each runner, plus LLVM 21 for clang-format) → noted, no defect;
  R (`release`) and Python (3.11, `pyproject.toml:11` requires 3.10 or later) → no defect; caches
  (`:54-59`) → no defect; `continue-on-error` → none present; triggers → S09b-003; uploads
  (`:101-109`, `if-no-files-found: ignore`) → not a finding, because the later jobs fail
  visibly if the file is missing.
- `.gitignore`: `*.json` → S09b-016; folder rules for folders that do not exist (`debug/`
  exists and is empty, `temp/` exists, `scratch/` exists) → no defect; `tmp/.gitkeep` →
  dismissed; folders neither tracked nor ignored by a folder rule: `tools/` (empty) and
  `build17/` (known) → no defect; naming → no violation.
- Naming (Q17 for 9b): no violation found in any tracked header, source, test or shell
  script outside `docs/`. Dismissed (nothing to report).
- Packaging: `pyproject.toml` wheel content → `artifacts` covers the scenario JSON
  (`:34`), the three JS files are tracked and included by the package path (`:31`); the
  placeholder fields are none (no author or URL in `pyproject.toml`). Dismissed, except
  S09b-012. `MANIFEST.in` → S09b-012. `r/DESCRIPTION` placeholder author → S05a-021
  (known). Dependencies against code: Python uses only `numpy` and `cffi` beyond the
  standard library (checked by import scan), which matches `dependencies` (`:12-15`). R:
  S09b-006. `r/.Rbuildignore` → S09b-013.
- `.clang-format` and `.clang-tidy`: `.clang-format` is used by `lint.sh format`
  (clang-format discovers it). `.clang-tidy` is used by `end-of-milestone.sh` only → S09b-010.
  Version: `DEVELOPMENT.md` names 21 → S09b-021.
- Sanitizers: none in any gate → S09b-005.
- The Heart, the version and the rename decisions (Q1, Q11, Q17) are decided work and are not
  reported again. Q11's requirement that `scripts/check-all.sh` compare all five version copies
  is not implemented yet (`check-all.sh` has no version check); it is decided work (Q11 "Implies").
