# Stage 5 prompt: R and Python bindings

**Model:** Sonnet, high effort. **Agents:** 4, one per slice (5a, 5b, 5c, 5d), run in
parallel. Each agent is told which slice it owns; everything above "Slices" applies to all.

**Before launch (review session):** prepare `$SCR/stage5` outside the repository, from the
commit below:
- `src/`: a `git archive` copy of `include`, `r`, `python`, `src` and `CMakeLists.txt`.
- `lib/`: a Release `libscs_api` built from that commit.
- `rlib/`: the R package, installed from `src/r` against `lib/`.
- `env.sh`: sets `SCR5`, `SCS_LIB_PATH`, `SCS_INCLUDE_PATH`, `PYTHONPATH`, `R_LIBS` and
  `PY` to those copies.
- `pytest_baseline.txt` and `testthat_baseline.txt`: the existing tests run against the
  copies.

Agents use these read-only.

---

You are running Stage 5<slice> of a staged code review of socialchoicelab
(`/Users/robiragan/Dropbox/SocialChoiceStudioDev/socialchoicelab`), commit `95f1860`. Your
slice is part of the R and Python bindings, the two thin layers over the C API. You review
for wrong results, crashes and leaks first, then behaviour that differs between R and
Python, then contracts, then design.

The code under review has not changed since Stage 4 (`2771655`); only review documents have.
Line numbers in Stage 2 reports refer to `3f19579` and in Stage 3 reports to `e6772eb`.

## Read first, in this order

1. `docs/reviews/2026_10_codebase_review/review_rubric.md`: rules, severity, finding
   format, the **Owner decisions** section, and the **Bindings (R / Python)** checklist.
   Follow it exactly.
2. `docs/reviews/2026_10_codebase_review/owner_questions.md`: the cross-cutting principle
   and every **answered** question (Q1–Q14, Q18), including "For reviewers" and "Implies".
   Q13 and Q14 are new. Q15–Q17 and Q19–Q33 are unanswered: behaviour they cover is an open
   question, not a defect.
3. `docs/reviews/2026_10_codebase_review/stage_01_architecture_map.md`, sections 1–7 and
   10.
4. The **"Contracts this layer provides"** sections of `stage_03h_header_contract.md`,
   `stage_03a_helpers_geometry.md`, `stage_03b_geometry_aggregation.md` and
   `stage_03c_rng_competition.md`. They state what the C API validates, the error codes it
   returns, who frees what, and how size queries behave. Rely on them instead of reading
   `scs_api.cpp`; read that file only to settle a specific question.
5. The **Findings** and **Out-of-slice notes** of those four reports, plus
   `copilot_findings.md`. You need the IDs so that you don't re-report them.

Then read **every line of your slice** in full. For each function in your slice, also read
the function with the same job in the other language (R for Python slices, Python for R
slices), enough to compare its arguments, defaults, checks and results.

## How to work

- **Calls into the C API.** For every call, check against `include/scs_api.h` and the Stage
  3 contracts: argument order and types; lengths passed; the size-query and fill pattern;
  return codes checked before any output is read; the error buffer read only after a
  failure; results copied before their owner is freed; NaN, empty and "not found" outputs
  handled.
- **Ownership.** Every handle and heap buffer is freed exactly once, on success **and** on
  every error path. Use after close or destroy gives a clear error, not a crash. Objects
  that depend on another handle keep it alive.
- **Input checks.** Types, shapes (flat vector or matrix, row or column order), lengths,
  NaN/Inf, empty input, integers that overflow 32 bits or are not whole numbers, negative
  counts, unknown strings. An input that crashes or aborts R or Python is P0.
- **Indexing.** R is 1-based and the C API is 0-based. Check that each index is shifted
  exactly once in each direction, including "no result" values.
- **R and Python must behave identically** (P1 when they don't): names, argument names,
  defaults, accepted inputs, return shapes, errors and edge cases. Differences that are only
  normal language style (a data frame or list in R, a NumPy array or dict in Python) are not
  findings if the content matches. Report a difference when you find it in your slice; Stage
  6 does the full inventory.
- **Error messages** follow the rubric's end-user rule: what failed, what was entered, how
  to fix it.
- **Owner decisions.** Apply each answer's "For reviewers" paragraph. Anything already in an
  "Implies" list is known work; report only instances the lists missed, with
  `Decision: Q<n>`.
- **Documentation in the code** (roxygen comments, docstrings): report claims that are wrong
  about what the function does. Do not report missing documentation that an "Implies" list
  already covers.
- **Known findings.** Where a Stage 2 or 3 finding says "Also affects: R/Python", do not
  report it again. Report only what the binding adds: it makes the problem worse, hides it,
  or lets one language reach it and not the other. Cite the earlier ID.
- **Demonstrate when you can.** Run `. $SCR/stage5/env.sh` first, where
  `SCR=/private/tmp/claude-501/s/078774551274/scratchpad`, then use `$PY` for Python and
  `Rscript` for R. Check once that both load from `$SCR/stage5`. Put your scripts and output
  in `$SCR/stage5<slice>/`. A demonstrated finding is `confirmed`; include the script path
  and the relevant output. Run anything that may crash in its own process.

## Hard constraints

- Do not modify any repository file except your output file. Do not commit. Do not use or
  rebuild the repository's `build/`, and do not change the shared `$SCR/stage5` copies.
- Do not run `scripts/check-all.sh`, `lint.sh format` or `check-bindings.sh` (they write
  to the repository). Do not install the R package anywhere except your own scratch folder.
- Never read or print `.env` or `.github_token`.
- Do not read `old_codebases/` or `agent_conversations/`.
- Do not start sub-agents.
- Plotting code is Stage 7, tests are Stage 6, and `service.py` is Stage 8. Note anything you
  notice there in one line under "Out-of-slice notes".
- If your slice turns out too large to read in full, stop and say which parts you did not
  read rather than skimming.

## Output

Write `docs/reviews/2026_10_codebase_review/stage_05<slice>_<name>.md`, using the structure
in the rubric, plus after Findings:

```
## R/Python differences
| Function | R | Python | Finding ID, or why it is not a defect |

## Tool leads checked
One line per lead listed for your slice: lead → finding ID / already known (ID) / not a
defect (why).
```

Do not use em dashes in the report. When done, reply with: your Summary section, the list of
finding IDs with severity and title, and any open questions for the owner.

---

## Slices

Line counts are at `95f1860`.

### 5a: R code → `stage_05a_r_code.md`

**Files (about 2,900 lines):** `r/R/` `competition.R`, `functions.R` lines 1–431,
`geometry.R`, `profile.R`, `scenarios.R`, `social.R`, `stream_manager.R`, `utils.R`,
`voter_sampler.R`, `voting_rules.R`, `winset.R`; `r/DESCRIPTION`, `r/NAMESPACE`.

**Not yours:** the C code behind `.Call` (5b), `competition_canvas.R`,
`spatial_voting_canvas.R`, `palette.R`, `functions.R` from line 432 (Stage 7).

**Leads:**
- Index shifts are split between R (`-1L`) and C (`+1`) (Stage 1 §10). List, per function,
  which side shifts, and check that none shifts twice or not at all.
- `make_dist_config` does not check weights (Stage 2b out-of-slice notes).
- The jitter documentation in `make_competition_step_config` is wrong (Stage 2d); find out
  whether Python has the same gap.
- `level_set_to_polygon` passes a caller-built level set without checking it (S03a).
- Step and termination values that are NaN or Inf pass through unchecked (S03c-002,
  S03c-006).
- Numbers that R silently truncates or turns into NA when converted to integer.
- `Winset$clone_winset` naming; R6 finalizers and use after `close`.

**Owner decisions:** Q3, Q4, Q6, Q7, Q8, Q9, Q10, Q11, Q14, Q18.

### 5b: R C code → `stage_05b_r_c_glue.md`

**Files (about 3,000 lines):** `r/src/` `competition.c`, `functions.c`, `geometry.c`,
`init.c`, `profile.c`, `social.c`, `stream_manager.c`, `voronoi.c`, `voting_rules.c`,
`winset.c`, `winset_1d.c`, `scs_r_helpers.h`, `Makevars`, `Makevars.win`.

**Leads:**
- `Rf_error` jumps out of the function, so memory from `malloc` or an open C API handle at
  that point leaks (Stage 1 §10). Check every path.
- `PROTECT`/`UNPROTECT` balance, and R objects used after an allocation that could free
  them. Run your functions under `gctorture(TRUE)` (or `gctorture2`) with small inputs, from
  a copy of the package installed in your own scratch folder.
- `build_dist_config` trusts the type and order of the list elements
  (`scs_r_helpers.h:38–53`).
- `init.c`: every registered routine's name and argument count matches its C definition and
  its `.Call` uses in `r/R/`; none is missing or unused.
- `level_set_to_polygon` in `functions.c`, and the lack of finiteness checks before
  `scs_winset_interval_1d` in `winset_1d.c` (Stage 3a out-of-slice notes).
- R `NA_integer_` and `NA_real_` reaching the C API; `length()` values above 32-bit int.
- Error text: is the C API message passed through, replaced or cut short? Python adds a
  prefix and R does not (already in `docs/status/follow_up_queue.md`; do not re-report).
- Leaks: run error paths in a loop under `MallocStackLogging=1 leaks --atExit`, and report
  only stacks that include `libscs_api`, `scs_` or `socialchoicelab.so` frames.

**Owner decisions:** Q4, Q9, Q10, Q11, Q14, Q18.

### 5c: Python infrastructure → `stage_05c_python_infra.md`

**Files (about 2,900 lines):** `python/src/socialchoicelab/` `_loader.py`, `_error.py`,
`_types.py`, `_stream_manager.py`, `_functions.py`, `_geometry.py`, `__init__.py`,
`scenarios.py`; `python/pyproject.toml`.

**Leads:**
- **Compare the cdef in `_loader.py` with `include/scs_api.h`, all of it:** every struct
  field, enum value, constant and function signature. Stage 3h found the known differences
  (four unbound functions, the missing `HUNTER_STICKER`, integer spellings). Confirm them
  with a script and report any other difference.
- Library search in `_loader.py`: the order of places searched, what happens with a wrong or
  missing `SCS_LIB_PATH`, and the error text.
- `DistanceConfig` and `LossConfig`: weights, exponents and lengths are not checked, although
  the docstring says "strictly positive" (Stage 2b out-of-slice notes). Check that the C
  memory behind a config stays alive during the call.
- `StreamManager` accepts a float seed (Stage 1 §10). Check seeds that are negative, above
  2⁵³ or above 2⁶⁴, and how R handles the same seeds.
- The dict path of `level_set_to_polygon` (Stage 3a out-of-slice notes), and
  `uncovered_set_boundary_2d` argument order against R.
- `_error.py`: which C error code becomes which exception, given S03a, S03b and S03h findings
  about inconsistent codes.
- `scenarios.py`: results and errors identical to R's `scenarios.R`.

**Owner decisions:** Q2, Q4, Q6, Q9, Q11, Q14, Q18.

### 5d: Python objects → `stage_05d_python_objects.md`

**Files (about 2,400 lines):** `python/src/socialchoicelab/` `_competition.py`,
`_profile.py`, `_social.py`, `_voting_rules.py`, `_winset.py`.

**Leads:**
- Handle lifetime: `__del__`, context managers, double close, use after close, exceptions
  raised inside a constructor, and interpreter shutdown.
- `is_majority_consistent` and `is_condorcet_consistent` do not check the index range, and R
  does (S02c-004). Look for other functions with the same gap.
- `profile_build_spatial([], voters)` (S03b and S02c out-of-slice notes).
- A mistyped stream name with `tie_break="random"` aborts Python (S03b-001, P0). Find every
  function in your slice that reaches it, and whether the binding could check the name
  first.
- Step and termination values that are NaN or Inf pass through unchecked (S03c-002,
  S03c-006).
- `_as_position_array` and similar helpers: 1D and 2D input, wrong shapes, integer arrays,
  arrays that are not contiguous, pandas or list input.
- Buffers returned as NumPy arrays: copied, or pointing at memory that is later freed.
- Defaults compared with R's: `k`, `threshold`, `tie_break`, stream names, counts.

**Owner decisions:** Q3, Q4, Q5, Q6, Q7, Q8, Q9, Q10, Q14.
