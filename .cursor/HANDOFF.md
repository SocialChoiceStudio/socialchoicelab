# Handoff

**Date:** 2026-12-22
**State:** `main` holds F01 to F16 and the removal of threshold loss (383d362). F09 is 726514d, with a style fix in d203b72. F10 is f1ec6a8. F11 is 5199573. F12 is 6ead2dc. F13 is a49ae58. F14 is 088f863. F15 is 5698113. F16 is c626b62.

## What is going on

The October 2026 codebase review is finished. The work now is its ranked fix plan: 96 fix packages, F01 to F96.

- Plan: `docs/reviews/2026_10_codebase_review/stage_11_synthesis.md` (section "Fix plan").
- Status of every finding: `docs/reviews/2026_10_codebase_review/findings_ledger.md`.
- Owner's design answers: `docs/reviews/2026_10_codebase_review/owner_questions.md`.
- How to make, check and record a fix: `.cursor/rules/Fix-Session-Workflow.mdc`.

## Finished

| Package | What | Pull request |
|---|---|---|
| F01 | Mistyped stream name no longer crashes R or Python; clearer message; Python garbage-collection freeze fixed | #9, #10, #11 |
| F02 | R and Python check vector lengths and settings before calling the library | #13 |
| F03 | R gives experiment positions and utility matrices in the right order | #14 |
| F04 | The Yolk is the true Yolk (Tovey 1992 method, exact CGAL linear programs); both band edges for an even number of voters; simple majority only; when the centre is not unique, the one closest to the voter mean (Q22) | #16 |
| F05 | Hare largest remainder compares remainders exactly, so the documented tie order decides tied last seats; tie rules and source (Pukelsheim 2017) documented | #17 |
| F06 | Nearby master seeds give unrelated run seeds; every multi-run experiment gives different numbers once | #17 |
| F07 | Competition engine: the Aggregator moves to its supporters' average in one move, as published (Q64), and stays put with no supporters; the Reflect boundary no longer hangs; no false cycles; a run where nobody moves reports "converged"; bad step, stopping and seat values are rejected at the start; stored rounds keep per-competitor results only | #18 |
| F08 | Voronoi regions: every site gets its region when a dividing line passes exactly through a corner of the box or of an earlier cut; tests check exact corners and that the regions add up to the box | none (f803d66, straight to `main`) |
| F09 | Indifference curves are built from the distance to the reference point, so Gaussian curves work for any status quo in 1D and 2D; `level_set_1d` gives an error for bad settings and is empty only for an unreachable level; Gaussian loss is accurate near distance 0; loss settings are one value in the C++ core | none (726514d, straight to `main`) |
| F10 | `uncovered_set_2d` reports two alternatives at the same point under their own indices (it reported both under the lower index); `is_condorcet_consistent` and `is_majority_consistent` refuse an index that names no alternative, in C++, the C API, R and Python; R and Python use one sentence for that error, and `is_pareto_efficient` uses it too | none (f1ec6a8, straight to `main`) |
| F11 | `level_set_to_polygon` checks the level set it is given, in the C API, R and Python: a polygon needs exactly 4 finite vertices, a radius or semi-axis must not be negative (0 is allowed), a superellipse exponent must be from 1 to 100, and a missing element is an error that names it (R reads the list by name; one case crashed R before). A Manhattan or Chebyshev level set reports the ideal point as its centre (it reported (0, 0)); the owner chose the real centre | none (5199573, straight to `main`) |
| F12 | Every C API function checks its counts before any arithmetic, with two shared helpers (`check_count`, `check_count_product`): a negative, zero or too-large count is an error that names the argument, the value and the range (before: reads past the array, the message "vector", or a Condorcet winner with no voters). Owner decision: 0 is refused wherever at least 1 is needed, so R and Python give an error for no alternatives or no voters where they returned NA or None, an empty profile or zeros | none (6ead2dc, straight to `main`) |
| F13 | An option number that names no option is an error in the C API, never a default (before: unknown loss ran as quadratic, unknown distance as Euclidean, unknown seat rule as plurality, and so on). The ten option types in the header are 32-bit whole numbers with named constants, not C enums; no structure changed size. An R settings list edited by hand to an unknown number is now an error | none (a49ae58, straight to `main`) |
| F14 | `competition_run_experiment` refuses positions, headings and voters that are not finite, with the same message as `competition_run`; the 1D winset refuses voters and a seat that are not finite; the strategy-kinds reader checks its buffer. Owner decision: the option `retain_traces` is removed from the C API, R and Python, because the records it kept could not be read | none (088f863, straight to `main`) |
| F15 | Seeds, whole numbers and stream names follow one rule in R and Python, with the same sentences. A seed is a single whole number from 0 to 2^53 - 1 (owner's decision; before, R turned -1, NaN or NA into seed 0 and Inf or 2^64 into seed 2^64 - 1 without a message, and Python raised raw errors). `skip`, `uniform_int` and `uniform_choice` take whole numbers in the same range; `uniform_choice` returns a double in R (it returned negative numbers for n above 2^31). A stream name is a single non-empty string, passed as UTF-8 from R through one glue helper (`scs_r_stream_name`). `register` refuses an empty list; in Python a single string is one name | none (5698113, straight to `main`) |
| F16 | The number of dimensions of a competition run follows the data, in R and Python with the same sentences: it is the number of position values per competitor (1 or 2), and the default `dist_config` (`NULL` in R, `None` in Python) is a weight of 1 on every dimension. The default call works for 1D and 2D data, the output of `draw_voters` goes straight in, and Python accepts flat vectors. A `dist_config` with weights must carry one per dimension. `num_runs` and round numbers must be whole numbers; Python checks its whole-number settings and stop flags (before, `max_rounds = 2.9` ran 2 rounds and `stop_on_convergence = "False"` counted as true). No `n_dims` argument was added (owner approved). In Python a single string for `strategy_kinds` is one competitor, as in R; this was not in the proposal and the owner approved it before the upload | none (c626b62, straight to `main`) |

## Next

**Owner decisions on 2026-12-21 (Q19, Q21), carried out the same day in 383d362:** threshold loss is removed from the C++ core, C API, R and Python, because no voting source for it was found. Asking for loss type "threshold" in R or Python is an error that lists linear, quadratic and gaussian. The ε rule is on the roadmap (`docs/status/ROADMAP.md`) as a future feature and is not part of this review. The Gaussian formula has a source: Poole and Rosenthal (1985), equation (2); the code matches it and the comments now say so. Since F13 a direct C caller that passes the old loss number 3 gets an error; R and Python reject the name first.

**F17: point arrays reject odd lengths and wrong shapes.** Rated M; the risk is that scripts that relied on silent flattening start to fail, so the demos are fixed in the same change. It touches Python and R and depends on F02, which is finished. Whether an n by 2 matrix is accepted is Q38 (F35), not F17. F17 also carries the part of S05b-008 that F16 left: whole numbers outside competition (for example `winset_2d(n_samples = NA)` reports "got -2147483648", `approval_scores_topk(k = 1.9)` uses 1, `draw_voters(n = 1.9)` draws 2 voters); S05a-013 in F17 names the same arguments.

**Rules for competition inputs (from F16):** the shape rule lives in one place per language, `.check_competition_shapes` (`r/R/competition.R`) and `_prepare_competition_args` (`python/src/socialchoicelab/_competition.py`), with the same sentences. A whole-number setting of a Python config class goes through `check_count` and a flag through `check_flag` (`_checks.py`); their sentences are the ones R's `.check_count` and `.check_flag` give.

**Left by F16, on purpose:** an R matrix of positions or voters is still read column by column with no error (Q38, Q65, F35). Python accepts "Hunter" and R refuses it (F19). Python's `DistanceConfig(distance_type="manhattan")` has no weights and follows the data, while R's `make_dist_config(distance_type = "manhattan")` carries 2 weights and gives an error for 1D data that says how to fix it (defaults are F19). A user who passes half the position numbers (2 numbers for 2 competitors meant as 2D) and no `dist_config` gets a 1D run; the result reports `n_dims = 1`, and a `dist_config` with weights turns the mistake into an error.

**Rules for new R and Python functions (from F15):** a seed goes through `.check_seed` (R, `r/R/utils.R`) or `check_seed` (Python, `python/src/socialchoicelab/_checks.py`), a whole number through `.check_whole` or `check_whole`, and a stream name through `.check_stream_name` or `check_stream_name`. The sentences in the two files must stay the same. In the R glue a stream name is read with `scs_r_stream_name` and a 64-bit whole number with `scs_r_whole` (`r/src/scs_r_helpers.h`), never with `CHAR(STRING_ELT(...))` or a cast of `asReal`.

**Left by F15, on purpose:** with no names registered, any stream name is accepted (documented design). A refused `StreamManager(...)` in Python still prints an "Exception ignored ... AttributeError" notice from the object's clean-up; that notice is S05c-012 (F67), and the new F15 tests make pytest report it as 19 warnings. The C API still accepts every 64-bit seed; the 2^53 - 1 limit is a rule of the R and Python layers.

**Rules for new C API functions (from F12 and F13):** a function that takes a count calls `check_count` as its first statement; an option is an `int32_t` with named constants, and a number that names no option is refused with `unknown_option_message`. See "Counts" and "Scalar domains" in `docs/architecture/c_api_design.md`. A public structure that changes must be changed in the header, in `python/src/socialchoicelab/_loader.py`, and in the two size tests (`CApi_Options` in `tests/unit/test_c_api.cpp`, `python/tests/test_struct_sizes.py`).

**Left by F12, on purpose:** the core still accepts a profile with no alternatives (S02c-007, F18); the C API now refuses it one layer earlier. A count that is in range but larger than the caller's array still reads past the array; the library cannot see an array's real length, and the header says so.

**Left by F14, on purpose:** reading the round-by-round record of each run of an experiment is a future feature (`docs/status/ROADMAP.md`). The core checks the step values that the selected step rule uses; a value the rule does not use (for example `jitter` under the random-uniform rule) is not read and not checked. The test with finite but extreme coordinates that S04f-013 asked for waits for S03a-007 (F64).

**GitHub checks:** the checks of the F10, F11 and F12 uploads passed on Linux and macOS. The check of the F13 and F14 upload passed on Linux and macOS. The check of the F15 upload (79faa2b) failed on Linux in the R and Python jobs: two F15 tests expected `uniform_choice("c", 3e9)` with seed 1 to return 2940058780, which is the macOS value. The whole-number draw uses `std::uniform_int_distribution`, whose values differ between Linux and macOS until Q4's project-owned algorithm replaces it, so a test must not expect an exact value from `uniform_int` or `uniform_choice` (exact `uniform_real` values did pass on both). The two tests were repaired on 2026-12-22 (b348bee), and the check of that upload passed on Linux and macOS. The check of the F16 upload has not been read.

**Left by F10, on purpose:** `scs_heart_2d` still finds indices by looking points up by coordinates, so it repeats an index for two alternatives at the same point; the Heart is removed in F40. The meaning of `is_majority_consistent` waits for Q28 (F30); the F10 tests on a cycle profile record today's meaning and are rewritten there if the meaning changes.

**Start of the next session:** start it in the main folder `socialchoicelab/`. Check that the folder matches GitHub and read the GitHub checks for the last upload.

**Note on S02d-009 (F07):** added to the ledger on 2026-12-21. The C API test it names (`CApi_Competition.RunTraceAndExportRoundData`) reads vote shares, vote totals and seat totals from a stored round, and seat shares for the final result only. No C API test calls `scs_competition_trace_round_seat_shares`; the review already lists this among functions no test calls (`stage_03c_rng_competition.md`, coverage summary; S06b-009 in F83 for R and Python).

**How fix work runs (owner's decision, 2026-12-21).** See `.cursor/rules/Fix-Session-Workflow.mdc`. One folder, on `main`: propose, the owner approves, change the files, record, upload. No separate copies, no branches, no pull requests, no merges. Agents had added those steps on 2026-12-19 and 2026-12-20 against the owner's intent; no agent may add steps to the process unless the owner asks. The same file says how to report a difference from the proposal and how to write a note (what changed, why, the consequence, whether it matters).

**Published definitions are followed (owner, 2026-12-20).** "Laver & Sergenti is the reference, not the target" is about their NetLogo or R code as an implementation, which the project does not have to copy. It is not about the definitions of algorithms or other logic. Where a fix touches a rule the cited literature defines, read the sources in `references/` first and propose the published rule; a departure is the owner's decision. Recorded under Q64 in `owner_questions.md`.

**Flags for the website:**
- From F16: none. The website passes `DistanceConfig(salience_weights=[1.0, 1.0])`, 2D positions, whole numbers and real booleans, all of which still work. It could now leave `dist_config` out, but it does not have to. The website has not been edited.
- From F15: one. `backend/app/models.py` declares `seed: int = 1` with no limits. A negative seed, or a seed above 2^53 - 1 (9007199254740991), now raises `ValueError` with a clear sentence from `StreamManager` (before: a raw `OverflowError` for a negative seed, and seeds up to 2^64 - 1 were accepted). The website should limit its seed field to 0 to 2^53 - 1, which is also the largest whole number JavaScript holds exactly. The website has not been edited.
- From F13: none. The website passes option names (`seat_rule`, `boundary_policy`, `objective_kind`) to the Python constructors, never numbers.
- From F14: none expected. The website calls `competition_run`, which already refused positions and voters that are not finite, and does not call `competition_run_experiment` or pass `retain_traces`. The website has not been edited.
- From F12: none expected. The website calls `competition_run`, which already refused fewer than 1 competitor or voter; only the wording of that error changes. The Shiny app calls `run_spatial_voting_mvp`. Neither has been edited.
- From F11: none. The website and the Shiny app do not call `level_set_2d`, `level_set_to_polygon` or the other level set and curve functions. The plot functions draw curves with `ic_polygon_2d`, which is unchanged.
- From F10: none. The website and the Shiny app do not call `uncovered_set_2d`, `is_condorcet_consistent`, `is_majority_consistent` or `is_pareto_efficient`.
- From F09: none. The website and the Shiny app do not call the level set or curve functions directly and never set a loss type. Indifference curves drawn by the plot functions are unchanged for linear and quadratic loss.
- From the removal of threshold loss (2026-12-21): none. The website and the Shiny app never set a loss type.
- From F08: none. The website does not use Voronoi regions.
- From F07: Aggregator paths change in every run with an Aggregator; a run where nobody moves under the cycle stop reports "converged"; long runs use less memory. No website code change is expected (it already requires a positive `signature_resolution` and a seat count of at least 1). The website has not been edited.
- From F05 and F06: Hare seat totals can change where remainders tie exactly, and experiment results change once for the same master seed. The website has not been edited for either.

**Correction to the review:** finding S02d-015 says Laver (2005) is not in `references/`. It is there, in `references/social_choice/core/`. The reference index still has no Laver or Fowler entries.

The Yolk is still not available in R or Python: binding it is F42, which also waits for Q23. A limitation found during F04 (`core_2d` misses some cores with an even number of voters) is in `docs/status/follow_up_queue.md`, as is a note from F07 on adding per-voter data back to stored competition rounds. 22 of the remaining packages wait for an owner answer; the plan's table says which questions block each one.

## Open decisions for the owner

See `docs/status/follow_up_queue.md`. The one that touches fix work: which Python error type the 17 pointer-returning C API functions should raise (one of them is `scs_competition_run`, which the website calls).

## Older context

The hosted web app work from October 2026 (Shiny app in `app/`, `service.py`, design notes in `docs/architecture/hosted_mvp_design.md`) is committed and part of `main`. Hosting provider and user pilot are still undecided. Desktop packaging was cancelled by the owner; do not restart it unless asked.
