# Stage 6 prompt: R/Python parity and the binding tests

**Model:** 6a Haiku; 6b, 6c, 6d Sonnet, high effort. **Agents:** 4, one per slice, run in
parallel. Each agent is told which slice it owns; everything above "Slices" applies to all.

**Before launch (review session):** reuse the Stage 5 copies in `$SCR/stage5` (the code has
not changed) and prepare `$SCR/stage6`:
- `env.sh`: the Stage 5 environment plus `SCR6`.
- `py_coverage.txt`, `r_coverage.txt`, `r_uncovered_lines.csv`: coverage of the Python and R
  packages by their own tests.
- `py_signatures.csv`, `r_signatures.csv`: every public function, method and default value,
  read from the installed packages by script (`sigs.py`, `sigs.R`).

Agents use these read-only.

---

You are running Stage 6<slice> of a staged code review of socialchoicelab
(`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`), commit `5e7e355`. This
stage asks two questions: do the R and Python packages behave identically, and would their
tests notice if they did not, or if the results were wrong?

The code has not changed since Stage 5 (`95f1860`); only review documents have.

## Read first, in this order

1. `docs/reviews/2026_10_codebase_review/review_rubric.md`: rules, severity, finding
   format, the **Owner decisions** section, and the **Bindings** and **Tests** checklists.
   Follow it exactly.
2. `docs/reviews/2026_10_codebase_review/owner_questions.md`: the cross-cutting principle
   and every **answered** question (Q1–Q14, Q18), including "For reviewers" and "Implies".
   Q15–Q17 and Q19–Q33 are unanswered: behaviour they cover is an open question, not a
   defect.
3. `.cursor/rules/R-Python-Layer-Parity.mdc`: the project's parity rule.
4. The **Findings** and **R/Python differences** sections of the four Stage 5 reports
   (`stage_05a_r_code.md`, `stage_05b_r_c_glue.md`, `stage_05c_python_infra.md`,
   `stage_05d_python_objects.md`). Several findings appear in more than one report. Cite
   their IDs; do not report them again.
5. The earlier reports listed for your slice, for their finding IDs.

Then read every line of the files in your slice.

## How to work (6b, 6c, 6d)

- **Assertions.** Each public function has tests whose assertions check values, not just "no
  error" or "an object came back". Expected values come from an independent source (hand
  calculation, a paper, a known case), not from the code's own output pasted back in; say
  which you suspect and why.
- **Same test in both languages.** Match the R and Python test files one to one. List each
  test that exists in one language only, and each pair whose inputs or expected values
  differ.
- **Would it catch it?** (Most important.) For every P0 and P1 finding in your slice's area,
  state one of: *a test asserts the wrong behaviour* (name it), *a test exists but cannot
  catch it* (why), or *no test*. Stage 11 uses this table to plan tests for the fixes.
- **Test data that hides errors.** Look for inputs that make a wrong answer look right: ties,
  symmetric points, square or one-row matrices, all weights equal, 1D data only, the same
  value for two arguments. Stage 5 found one: the `profile_from_utility_matrix` test passes
  although the function reads the matrix in the wrong order (S05a-001).
- **Owner decisions.** A test that contradicts an answered question is a finding. Heart tests
  and `layer_yolk` tests are known (Q1, Q14): do not report the listed ones again.
- **Edge cases** from the rubric checklist: which are tested, which are missing.
- **Determinism.** Fixed seeds; no dependence on time, test order, files left behind, network
  or screen size.
- **Skipped tests.** Tests that skip themselves when something is missing can hide a broken
  install. Say when each skip applies, and whether CI would notice.
- **Coverage.** Use the prepared coverage to name untested code that matters, not to restate
  percentages.
- **Demonstrate when you can.** Run `. $SCR/stage6/env.sh` first, where
  `SCR=/private/tmp/claude-501/s/078774551274/scratchpad`, then use `$PY` and `Rscript`. To
  show that a test cannot catch a bug, copy the package into your own scratch folder, break
  the function there, and run the unchanged test against the copy. A demonstrated finding is
  `confirmed`; include the script path and output.

Severity for test findings: a test that asserts behaviour that is a P0/P1 bug, or a P0/P1 bug
with no test that could catch it, is **P1**; other gaps and weak assertions are P2; naming and
duplication are P3. Group gaps of the same kind into one finding. Do not re-report the
underlying code bug; cite its ID. A difference in behaviour between R and Python that Stage 5
did not list is **P1**.

## Hard constraints

- Do not modify any repository file except your output file. Do not commit. Do not use or
  rebuild the repository's `build/`, and do not change the shared `$SCR/stage5` and
  `$SCR/stage6` copies. Put your own files in `$SCR/stage6<slice>/`.
- Do not run `scripts/check-all.sh`, `lint.sh format` or `check-bindings.sh` (they write
  to the repository). Install the R package only into your own scratch folder.
- **No crash windows.** Every R or Python process that might crash must install the quiet
  handler before calling the library, and runs in its own process:
  - R, after `library(socialchoicelab)`:
    `dyn.load(Sys.getenv("QUIET")); invisible(.C("quiet_crashes"))`
  - Python, after `import socialchoicelab`:
    `import os, ctypes; ctypes.CDLL(os.environ["QUIET"]).quiet_crashes()`

  A crash then shows as exit code 128 + signal (134, 138 or 139). Do not repeat crashes
  Stage 5 already demonstrated.
- Do not open a browser, a viewer or a plot window.
- Never read or print `.env` or `.github_token`.
- Do not read `old_codebases/` or `agent_conversations/`.
- Do not start sub-agents.
- If your slice turns out too large to read in full, stop and say which parts you did not
  read rather than skimming.

## Output

Write your output file in `docs/reviews/2026_10_codebase_review/`, using the structure in the
rubric. Slices 6b, 6c and 6d add, after Findings:

```
## Findings map
| Earlier finding | Severity | Status: wrong-behaviour test / cannot catch / no test | Test name or note |

## Tests in one language only
| Test | R | Python | Note |
```

Do not use em dashes in the report. When done, reply with: your Summary section, the list of
finding IDs with severity and title, the count of earlier P0/P1s that no test could catch, and
any open questions for the owner.

---

## Slices

### 6a: signature inventory → `stage_06a_signature_inventory.md`

**Inputs:** `$SCR/stage6/py_signatures.csv` and `$SCR/stage6/r_signatures.csv`, plus
`r/NAMESPACE` and `python/src/socialchoicelab/__init__.py` to check that nothing is missing
from them.

Build one table that covers **every** row of both files, matched by name. Match methods by
class (`Winset$bbox` with `Winset.bbox`). Columns: name in R, name in Python, arguments in R,
arguments in Python, and the difference. Use these difference types:
- **only in R** or **only in Python**;
- **different function name** for the same job (e.g. `clone_winset` and `clone`);
- **different argument name** (e.g. `n_samples` and `num_samples`);
- **different argument order**;
- **different default value**;
- **different grouping** (e.g. one `status_quo` vector in R and two numbers in Python);
- **same**.

Write the table with a script, not by hand, then check it: the number of rows must account
for every row of both input files, and say so in the report. Spelling variants that R adds on
purpose (`line_colour` beside `line_color`) and `NULL` beside `None` are not differences.

Then list the real differences as findings, grouped by type, with at most one finding per type
and every function named in it. Where Stage 5 already reported a difference (S05a-009,
S05c-002, S05c-003, S05d-005), put it in the table with that ID and do not count it as new.
The sections "How to work" and "Findings map" do not apply to this slice.

### 6b: non-plot behaviour and tests → `stage_06b_behaviour_tests.md`

**Files (about 2,900 lines):** R `test_competition.R`, `test_config.R`, `test_functions.R`,
`test_geometry.R`, `test_objects.R`, `test_package.R`, `test_scenarios.R`,
`test_voter_sampler.R`, `test_voting_social.R`, `helper_lib.R`, `tests/testthat.R`; Python
`test_b5.py`, `test_b8.py`, `test_competition.py`, `test_import.py`, `test_scenarios.py`,
`test_voter_sampler.py`.

**Also do:** compare behaviour directly. Write one set of inputs as a JSON file, run it
through every public non-plot function in both languages, and compare the results, errors and
missing values. Use asymmetric data without ties, then ties, then bad input. Stage 5a ran a
139-value comparison (`$SCR/stage5a/`); build on it and cover what it left out: errors, empty
input, `k` and threshold variants, non-Euclidean distances, all voting-rule variants, winset
operations, experiments.

**Earlier reports:** all four Stage 5 reports; `stage_03a`, `stage_03b` and `stage_03c` for
their P0/P1 findings that say "Also affects: R/Python".
**Owner decisions:** Q2–Q11, Q18.

### 6c: static plot tests → `stage_06c_static_plot_tests.md`

**Files (about 1,800 lines):** R `test_plots.R`, `test_palette.R`,
`compound_api_interactive_common.R`, `test_compound_api_interactive.R`; Python
`test_plots.py`, `test_palette.py`, `test_compound_api_interactive.py`.

**Also do:** build the same plots in both languages (every `layer_*` function, with and
without `dist_config`; every theme) and compare the data sent to the browser field by field.
The plotting code itself is Stage 7; read it only as needed to judge the tests.

**Leads:** which tests check coordinates, and which only check that a layer exists; whether
any test would notice the local Euclidean circle (Q13) or a wrong contour ring; palette values
identical in both languages.
**Owner decisions:** Q5, Q13, Q14.

### 6d: competition canvas tests → `stage_06d_competition_canvas_tests.md`

**Files (about 1,850 lines):** R and Python `test_competition_canvas_1d`, `_ic`,
`_save_load`, `_voronoi`, `_winset`.

**Also do:** build the same animation in both languages (1D and 2D; with and without
indifference curves, winsets, Voronoi cells and overlays; a non-Euclidean run) and compare the
data sent to the browser field by field. Save in one language and load in the other.

**Leads:** whether any test checks the distances in the statistics panel (Q13) or runs a
weighted or non-Euclidean competition; Voronoi with competitors at the same position (Q7);
the size limits `ic_max_curves` and `winset_max`; saved files from another version.
**Earlier reports:** `stage_02d_competition.md`, `stage_03c_rng_competition.md`.
**Owner decisions:** Q5, Q7, Q8, Q10, Q13.
