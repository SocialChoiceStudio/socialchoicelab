# Codebase review — October 2026

Top-to-bottom review of socialchoicelab (and, in Stage 8, socialchoicestudiowebsite).
Review only: no source changes are made during the review. Fixes come afterwards from
the ranked plan produced in Stage 11.

Every review agent reads [review_rubric.md](review_rubric.md) first and writes its output
to `stage_NN_<area>.md` in this folder. Agent prompts live in [prompts/](prompts/).

Excluded: `old_codebases/`, `agent_conversations/`, vendored third-party code
(e.g. `r/inst/htmlwidgets/lib/three/`, Eigen).

## Stages

| # | Stage | Agents | Model / effort | Status |
|---|---|---|---|---|
| 0 | Baseline: builds, tests, sanitizers, warnings, coverage, lint, repo inventory | 1 | Sonnet / medium | done (stage_00_baseline.md) |
| 1 | Architecture map and stated invariants | 1 | Opus / high | done (stage_01_architecture_map.md) |
| 2 | C++ core: 2a core+rng+preference, 2b geometry, 2c aggregation, 2d competition | 4 | Opus / high | done (stage_02a–d); S02a-001, S02b-001, S02b-003 fixed early in PR #1 (01f5aba) |
| 3 | C API: 3h header contract; `scs_api.cpp` slices 3a/3b/3c (line ranges recomputed at `e6772eb` in prompts/stage_03_c_api.md); run `test_c_api` and the Python/R tests under macOS `leaks --atExit` (LeakSanitizer is unavailable with Apple clang, per Stage 0) | 4 | Opus / high | done (stage_03h, stage_03a–c); 1 P0, 17 P1, 23 P2, 17 P3 |
| 4 | C++ tests: 4a core/preference, 4b geometry I, 4c geometry II, 4d aggregation+competition, 4e/4f `test_c_api.cpp` halves (line ranges recomputed at `2771655` in prompts/stage_04_cpp_tests.md) | 6 | Sonnet / high | done (stage_04a–f); 0 P0, 36 P1, 64 P2, 21 P3 |
| 5 | Bindings: 5a R code, 5b R C glue, 5c Python infra (incl. cdef vs. `scs_api.h` diff), 5d Python objects (line counts at `95f1860` in prompts/stage_05_bindings.md) | 4 | Sonnet / high | done (stage_05a–d); 9 P0, 17 P1, 23 P2, 24 P3, with overlap between slices |
| 6 | Parity: 6a signature inventory; 6b non-plot behaviour + binding tests; 6c static plot tests; 6d competition canvas tests (prompts/stage_06_parity.md) | 4 | 6a Haiku; 6b–6d Sonnet / high | done (stage_06a–d); 1 P0, 22 P1, 22 P2, 11 P3 |
| 7 | Plotting + JS: 7a static plot bindings, 7b competition/surface bindings, 7c static JS, 7d competition JS (prompts/stage_07_plotting_js.md) | 4 | Sonnet / medium | done (stage_07a–d); 0 P0, 13 P1, 35 P2, 18 P3, with overlap between slices |
| 8 | Shiny app + `service.py` + website backend and page (library at `10e7286`, website at `03d9c52`; prompts/stage_08_app_website.md) | 1 | Sonnet / high | done (stage_08_app_website.md); 0 P0, 6 P1, 14 P2, 8 P3; all 6 P1 re-checked by the review session |
| 9 | Docs and hygiene, split in four for size at `cd45c04`: 9a status and root documents and rule files, 9c architecture and development documents; 9b build, CI, scripts and hooks, 9d demos, duplicated and generated files (prompts/stage_09_docs_hygiene.md) | 4 | Haiku / medium | done (stage_09a–d); 0 P0, 13 P1, 29 P2, 44 P3 as the reviewers rated them. Re-check of the 13 P1 by the review session: 6 hold, 5 are confirmed but rated P2, 1 repeats S05a-008, 1 is not confirmed (notes in each report) |
| 10 | Adversarial verification of every P0/P1: 158 findings (15 P0, 143 P1) at `cbeb486`, one checker per report by the owner's choice (prompts/stage_10_verification.md) | 32 | Opus (Stage 2, Stage 3, Copilot findings), Sonnet (rest) | done (stage_10_verification.md, stage_10_verdicts/); none refuted; 107 confirmed as rated, 37 confirmed with another severity, 6 partly right, 5 decided work, 3 fixed. After the check: 11 P0, 100 P1, 41 P2, 2 P3, 4 none |
| 11 | Synthesis: dedupe, cross-cutting themes, ranked fix plan (at `1706c61`; prompts/stage_11_synthesis.md) | 1 | Opus / high | done (stage_11_synthesis.md, findings_ledger.md); 563 findings, 539 after merging 24 repeats; final severity 10 P0, 90 P1, 267 P2, 168 P3, 4 none; 96 fix packages, 74 ready now and 22 waiting for an owner answer |

Exact files and line ranges for every slice are in
[stage_01_architecture_map.md](stage_01_architecture_map.md) §9.

Every agent from Stage 2 on also reads [owner_questions.md](owner_questions.md); the
owner's answers there define intended behaviour.

Stages 0 and 1 run alone. Agents within a later stage may run in parallel; stages run one
at a time so the rubric can be adjusted between them.

## Where to run sessions

- **Review (Stages 0–11):** run from the workspace folder
  (`SocialChoiceStudioDev/`), because the review spans both projects.
- **Before Stage 8:** `socialchoicestudiowebsite/` must be its own git repository.
  Done 2026-10-13: private repo SocialChoiceStudio/socialchoicestudiowebsite, initial
  commit `03d9c52`. Stage 8 reviews that commit.
- **Fix phase (after Stage 11): switch workspaces.** Start each fix session directly in
  `socialchoicelab/` (or `socialchoicestudiowebsite/` for website fixes), not the workspace
  folder, so the Claude app's diff pane, worktrees, and PR/CI tracking work.

## Files

- `review_rubric.md` — severity scale, finding format, checklist, agent rules.
- `owner_questions.md` — design questions raised by reviewers, with the owner's answers.
- `prompts/stage_NN_*.md` — the exact prompt given to each agent.
- `stage_NN_<area>.md` — each agent's findings.
- `stage_10_verification.md`: the Stage 10 verdict on every P0 and P1 finding;
  `stage_10_verdicts/` holds each checker's full verdicts.
- `copilot_findings.md` — verified issues from GitHub Copilot's reviews of PRs #1 and #3
  (SCP-nnn); Stages 10 and 11 include them.
- `stage_11_synthesis.md`: the plain-words summary, the themes, and the ranked fix plan
  (96 fix packages).
- `findings_ledger.md`: every finding with its final severity, status, fix package and the
  owner questions that block it (built by script from the Stage 11 assignments).
