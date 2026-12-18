# Stage 06b: non-plot behaviour and tests
Model / effort: Sonnet 5.5 / high   Commit: 5e7e355   Files reviewed: 17 files, 2,991 lines, every line. R (11 files, 1,455 lines): `r/tests/testthat/` `test_competition.R` (170), `test_config.R` (81), `test_functions.R` (305), `test_geometry.R` (217), `test_objects.R` (220), `test_package.R` (3), `test_scenarios.R` (105), `test_voter_sampler.R` (88), `test_voting_social.R` (250), `helper_lib.R` (12) and `r/tests/testthat.R` (4). Python (6 files, 1,536 lines): `python/tests/` `test_b5.py` (530), `test_b8.py` (356), `test_competition.py` (174), `test_import.py` (243), `test_scenarios.py` (130), `test_voter_sampler.py` (103).
Not read: nothing in the slice was skipped. I read library code only where a test result depended on it (`r/src/competition.c`, `r/R/profile.R`, `r/R/competition.R`, and the Python wrapper for the same function).

Scratch folder (called `$S6B` below): `/private/tmp/claude-501/s/078774551274/scratchpad/stage6b/`. Everything ran against the shared `$SCR/stage5` copies (R package 0.3.0, Python package 0.3.0, `libscs_api` 0.2.0). I changed nothing in `$SCR/stage5` or `$SCR/stage6`. Every R or Python process that could crash installed the quiet crash handler first, and crash-prone cases ran one per process.

## Summary
- **Counts:** 1 P0, 7 P1, 6 P2, 3 P3 (17 findings). The P0 is new library code (S06b-001), confirmed by running R and Python side by side. Two P1 differences between R and Python are new (S06b-007, S06b-008). The other findings are about tests.
- **Most important (S06b-001, P0):** R `CompetitionExperiment$run_final_positions()` returns the final positions in the wrong array layout whenever an experiment has two or more runs and two or more competitors, so the value for one run and competitor shows up under another. Python is correct. The R test asserts the wrong layout (test_competition.R:109-111): when I correct the layout, the unchanged test fails. Stage 5b said every matrix returned by the R glue is transposed; this one is not.
- **Behaviour comparison:** I ran 6,398 cases through every public non-plot function in both languages: asymmetric data without ties 3,543, ties 2,437, bad input 418. They cover 15 distance configurations, 8 loss configurations, all voting-rule variants, winset operations, 133 competition runs, 16 experiments and all 34 scenarios. 5,940 cases give the same result in both languages. In those, 86,414 values agree: numbers to a relative difference of 5e-15, which is the precision of the JSON text (41,503 of them are bit-identical), plus booleans and strings. Every difference is either a Stage 5 finding (listed under "Behaviour comparison") or new (S06b-001, S06b-007, S06b-008). Ties agree exactly, including random tie-breaks with the same seed.
- **Would it catch it:** the Findings map has 54 rows for earlier P0/P1 findings in this area (some rows share one root cause). 35 have no test, 12 have a test that cannot catch them, 4 have a test that asserts the wrong behaviour, and only 3 are caught (S02a-001, S02b-001 and S02b-003, whose tests cite the review finding). So 51 of 54 cannot be caught by any test in these files. S06b-001 is a further case of a test asserting wrong behaviour.
- **Tests are weak at the value level.** A sweep that corrupts the return value of 85 public functions and methods, one at a time, found that no assertion notices the corruption for 39 Python targets and 16 R targets (S06b-009). The fixture shared by 4 R files and 2 Python files makes every voter equidistant from two alternatives (S06b-011). R tests never pass a matrix, and R reads matrices column by column (S06b-003).

## Contracts this layer provides
For Stage 11 and later. "Verified" means run in `$S6B`.

**Behaviour parity (non-plot functions).** Verified for the inputs in `gen_cases.py`.
- For asymmetric data without ties, and for exact ties, R and Python return the same values for: `calculate_distance`, `distance_to_utility`, `normalize_utility`, `level_set_1d`, `level_set_2d`, `level_set_polygon_2d`, `level_set_to_polygon`, `ic_interval_1d`, `ic_polygon_2d` (15 distance configurations, 8 loss configurations); `convex_hull_2d`, the three centrality functions, `majority_prefers_2d`, `weighted_majority_prefers_2d`, `pairwise_matrix_2d`, `copeland_scores_2d`, `copeland_winner_2d`, `has_condorcet_winner_2d`, `condorcet_winner_2d`, `core_2d`, `uncovered_set_2d`, `uncovered_set_boundary_2d` (k from 1 to n and "simple", grid 2 to 15); every voting rule (plurality, Borda, anti-plurality, five scoring-rule weight vectors, approval spatial at five thresholds, approval top-k for every k), `rank_by_scores`, `pairwise_ranking_from_matrix`, Pareto and Condorcet predicates for every alternative; profile generators, `draw_voters`, `StreamManager` draws; `Winset` (`is_empty`, `bbox`, `contains`, `boundary`, `clone`, four boolean operations, weighted with integer weights, veto); all 34 scenarios (except `status_quo`, S05c-004); `competition_run` with all four strategies in 1D and 2D, three step kinds, three boundary policies, two seat rules, both objectives and every termination rule; `competition_run_experiment` (except `run_final_positions`, S06b-001).
- Index convention: R index minus 1 equals the Python index for every function that returns or takes an index (also confirmed for the trace accessors, with out-of-range values giving an error in both).
- Random tie-breaks and all seeded draws agree for the same seed, including a seed of 2^53.
- Error behaviour: of 305 bad-input cases where both languages raise an error, the text is identical (after removing language prefixes) in 257 and differs in 48. The status (error or no error) differs in the cases listed in "Behaviour comparison".

**What the two test suites guarantee.**
- R: 136 tests (527 expectations) in these files, all pass, about 1 s. Python: 159 tests, all pass, 0.3 s. No test uses time, files, network, screen size, or test order. Seeds are fixed. Re-running 184 stochastic cases gives identical output in both languages.
- The suites guarantee that functions run on three well-formed small inputs and return the right type and shape. They do not guarantee values for most functions (S06b-009), non-Euclidean metrics (S06b-010), tie handling (S06b-011), weighted rules (S06b-005), or any competition feature other than a 1D sticker run and a 2D hunter run (S06b-006).
- Nothing in these files tests Heart or Yolk code; there is no Heart or Yolk code to remove in the slice.

## Findings

### S06b-001 [P0, confirmed] R `run_final_positions()` returns the array in the wrong layout, and the R test asserts that layout
- **Where:** r/src/competition.c:736-763 (`r_scs_competition_experiment_run_final_positions`), compare :674-703 (`run_final_vote_shares`, which transposes with `dst[run + c * num_runs] = tmp[run * n_competitors + c]`); r/tests/testthat/test_competition.R:109-111 (expected value).
- **What:** The C API fills the buffer in C order (run, then competitor, then dimension). The glue passes it to R with dimensions `c(num_runs, n_competitors, n_dims)` and no reordering, but R reads an array in column-major order. The documented layout is "run x competitor x dimension" (r/R/competition.R:243). Python reshapes correctly (python/src/socialchoicelab/_competition.py:556-558).
- **Failure scenario:** `$S6B/t_exp2d.R` and `t_exp2d.py`: three stickers at (0.1, 0.2), (0.3, 0.4), (0.5, 0.6), two runs. Python gives the same 3 x 2 matrix for both runs. In R, `a[2, , ]` is not the second run: `a[1, , 1]` is (0.1, 0.3, 0.5) but `a[2, , 1]` is (0.2, 0.4, 0.6), and the slice for dimension 2 equals the slice for dimension 1. The existing 1D test (3 runs, 2 competitors, stickers at 0 and 3) expects `array(c(0, 3, 0, 3, 0, 3), dim = c(3, 2, 1))`, which says that run 2 has competitor 1 at 3. The correct array is `c(0, 0, 0, 3, 3, 3)`. In the comparison, `run_final_positions` is the only field that differs, in 10 of the 16 experiment cases (`exp_*`, `b_exp_seed0`, `b_exp_runs1`). `$S6B/demo_fix_exp.R` replaces the method by a correct one and runs the unchanged test file: `competition_run_experiment returns summary statistics` fails. A user who reads final positions from an R experiment gets wrong numbers and no error.
- **Suggested fix:** Copy with the same index mapping as the vote shares (or build the array with `aperm`), change the test expectation to the correct array, and add a 2D test with distinct positions per competitor and at least two runs.
- **Also affects:** Stage 5b's contract ("matrices are returned column-major with the transposition done in the glue") is not true for this routine. No R code in the package calls the method.

### S06b-002 [P1, confirmed] The default-loss tests in R and Python contradict each other
- **Where:** r/tests/testthat/test_config.R:37-43 (`loss_type` is 0L, linear); python/tests/test_import.py:46-48 (`loss_type == "quadratic"`); r/tests/testthat/test_functions.R:52-64.
- **What:** Each language pins its own default. S05a-008 and S05c-002 report that the defaults differ and leave the choice open (S05a-008 question 1). The two tests assert opposite behaviour for the same call. The R `distance_to_utility` tests (u(0) = 0, non-increasing) pass under linear and quadratic loss.
- **Failure scenario:** Whichever default the owner chooses, exactly one of the two config tests fails, and no test compares the two languages. In the comparison, `distance_to_utility(2)` is -4 in Python and -2 in R, `normalize_utility(-1, 4)` is 0.9375 and 0.75, and `level_set_1d(0, 1, -4)` differs (`dflt_*`, 5 cases).
- **Suggested fix:** After the decision, keep one config test per language and add a value test with the same inputs in both languages (`distance_to_utility(2)` and `level_set_1d`).
- **Also affects:** S05a-008, S05c-002.

### S06b-003 [P1, confirmed] R tests never pass a matrix, and R reads matrices column by column
- **Where:** every R test file (all points are `c(...)` vectors); r/R/profile.R:127-132 and the `as.double(...)` calls in the R wrappers of every function that takes points.
- **What:** R users naturally pass an n-by-2 matrix of points or an n_voters-by-n_alts matrix of utilities. `as.double()` lists a matrix column by column, but the C API reads row by row. Stage 5a found this for `profile_from_utility_matrix` (S05a-001) and Stage 5d for `profile_build_spatial` (S05d-003). The same happens in 10 of the 12 point-taking functions I tried (`$S6B/t_matrix_in.R`): `pairwise_matrix_2d`, `copeland_scores_2d`, `uncovered_set_2d`, `profile_build_spatial`, `approval_scores_spatial`, `convex_hull_2d`, `centroid_2d`, `marginal_median_2d`, `winset_2d` and `uncovered_set_boundary_2d` all change result when the same data is passed as a matrix. The two that agree (`core_2d`, `majority_prefers_2d`) did so on this data (no core, same majority). No R test would notice.
- **Failure scenario:** the data of the R test (test_objects.R:119-128), `c(3, 2, 1, 1, 2, 3)`, is passed as a flat vector in the test. As a 2 x 3 matrix with `byrow = TRUE`, R exports voter 1 as (1, 3, 2) and voter 2 as (3, 1, 2), where the correct rankings are (1, 2, 3) and (3, 2, 1). The test's assertions (first choice of each voter) still hold for that wrong output (`$S6B/t_um_test_data.R`). With three voters and utilities (1, 2), (2, 1), (1, 5), R ranks alternative 2 first for all three voters; the correct first choices are 2, 1, 2. The comparison finds 58 R/Python differences in profiles built from utility matrices (34 asymmetric cases, 24 tie cases). Stage 5d's sentence "R's `profile_from_utility_matrix` with a matrix is handled correctly by the glue" is wrong; S05a-001 is right. Python is correct, but its test (test_import.py:213-220) would also pass a mutant that reads the matrix column by column (`util_matrix_column_major`: 0 failing tests).
- **Suggested fix:** Add R tests that pass matrices to every point-taking function and to `profile_from_utility_matrix` with a no-ties 3 x 2 matrix, and the matching Python test with a no-ties matrix.
- **Also affects:** S05a-001, S05d-003.

### S06b-004 [P1, confirmed] No test passes malformed input to the functions where Stage 5 found crashes or silent misreads
- **Where:** all files in the slice; see the Findings map rows S05a-002, -003, -004, -006, -007, S05b-001 to -004, -006, -007, S05c-001, S05d-001 to -003, S03b-001, S03c-001, -002.
- **What:** The tests give each function a well-formed input of the expected length and nothing else. There is no test with a zero-length or `NULL` config value, an empty vector, an odd-length coordinate vector, a vector shorter than its partner (weights, utilities, positions, headings), an `NA`, a negative or huge seed, a mistyped stream name with `tie_break = "random"`, or a non-finite competition input. R and Python give the same silent result or the same crash for most of these, so a fix would also go untested.
- **Failure scenario:** with the quiet handler, `calculate_distance(numeric(0), numeric(0))` ends the R process (exit 139) while Python raises "scs_calculate_distance: null pointer or non-positive n_dims" (`b_calc_empty`). `competition_run` with two strategy kinds and three starting positions runs in R and raises in Python (`b_comp_kinds_len_mismatch`). A seed of -1 or 2^64 gives a stream in R and an `OverflowError` in Python (`x_seed_*`). None of these is covered, and a test for the stream-name typo would abort the test process today (S03b-001).
- **Suggested fix:** One group of malformed-input tests per language, written after the Stage 11 fixes so that each expects a clear error: zero-length config values, wrong lengths, `NA`, bad seeds, unregistered stream name, NaN and Inf in competition inputs.
- **Also affects:** the underlying defects are in the Findings map.

### S06b-005 [P1, confirmed] The weighted functions are never value-tested, and R never calls two of them
- **Where:** r/tests/testthat/test_functions.R:241-248; python/tests/test_b5.py:182-185; python/tests/test_import.py:160-169.
- **What:** `weighted_majority_prefers_2d` is checked for return type only in both languages. `weighted_winset_2d` is called in Python only, and the result is checked for `is_empty()` being a bool. `winset_with_veto_2d` is called in Python only, with the same check. R has no test that calls `weighted_winset_2d` or `winset_with_veto_2d`.
- **Failure scenario:** these mutants leave every test green: `weighted_majority_prefers_2d` that ignores the weights (R and Python), `weighted_majority_prefers_2d` that always returns TRUE (R and Python), `weighted_winset_2d` that ignores the weights (Python), `weighted_winset_2d` and `winset_with_veto_2d` removed (R) (`$S6B/demoplug.py`, `demo_mut_r.R`). The comparison shows real differences the tests could check: `weighted_majority_prefers_2d` with weights (1, 1) and one voter on each side returns TRUE in both languages while `majority_prefers_2d` returns FALSE for the same split (S02b-006, `x_q6_wmaj_half`).
- **Suggested fix:** Known-answer tests: weights (1, 1, 2.004) with the two light voters on one side (must lose), equal weights against `majority_prefers_2d` and `winset_2d`, a weight vector of the wrong length (must raise), and the same cases in both languages. Q6 will change the semantics; write the tests for the decided behaviour.
- **Also affects:** S05c-001, S05d-001, S02b-006; Decision: Q6.

### S06b-006 [P1, confirmed] The slice's tests run a 1D sticker and a 2D hunter and nothing else of the competition engine
- **Where:** r/tests/testthat/test_competition.R, test_voter_sampler.R:58-82; python/tests/test_competition.py, test_voter_sampler.py:68-97.
- **What:** The strategies run are `sticker`, `hunter` (2D, five rounds, two competitors, only the class and the round count are checked) and `hunter_sticker` (to be removed, Q8). No test runs an Aggregator or a Predator, a step kind other than `fixed`, a boundary policy other than the default, the Hare seat rule, `seat_share` objective, jitter, `stop_on_cycle`, `stop_on_no_improvement`, `retain_traces`, a non-Euclidean distance in a run, weights other than 1 and (2, 1), or a run with more than three voters and two competitors. R coverage over the whole R suite confirms the first point: the `aggregator` and `predator` branches in `competition_run` and `competition_run_experiment` are uncovered, and so are `round_seat_shares` and `mean_final_seat_shares`. `final_positions` is not called in this slice.
- **Failure scenario:** the P1 findings S02d-001 (Aggregator with no supporters), S02d-002 (`share_delta_proportional` never moves), S02d-003 (`reflect` loops forever), S02d-004 (cycle signature), S02d-005, S03c-001 and S03c-002 (non-finite values) cannot be caught. The comparison shows the engine itself agrees between R and Python on 133 runs covering all of these options, so a binding-level test is feasible and cheap. The one defect in this area that the comparison did find (S06b-001) sits in an accessor that no 2D, multi-run test reaches.
- **Suggested fix:** Add one small known-answer run per strategy (1D, hand-checkable), per step kind, per boundary policy, per seat rule and per objective, and the termination rules, in both languages; check positions and vote totals, not only the class.
- **Also affects:** S02d-001 to -006, S03c-001, -002.

### S06b-007 [P1, confirmed] R and Python accept different spellings of string arguments
- **Where:** r/R/utils.R:40, :92, :130, :205, :213, :222, :273 and r/R/competition.R:273, :320 (exact-match `switch` on distance type, loss type, step kind, seat rule, boundary policy, objective, tie break and strategy kind); python/src/socialchoicelab/_types.py:140, :175, :208, :233, _voting_rules.py:49, _competition.py:103, :130, :133, :136, :155 (`.lower()` on the same arguments).
- **What:** Python lower-cases these arguments before checking them; R does not. Stage 5c recorded the distance and loss spellings as "not a defect". The same difference also holds for `tie_break` and for all competition strings, which Stage 5 did not list.
- **Failure scenario:** `plurality_one_winner(p, tie_break = "SMALLEST_INDEX")` returns 0 in Python and raises "tie_break must be ..." in R (`b_rule_tb_upper`). `calculate_distance` with `"EUCLIDEAN"` or `"Manhattan"`, `distance_to_utility` with `"LINEAR"`, `competition_run` with kinds `"Hunter"`, `"Aggregator"`, `"STICKER"`, seat rule `"PLURALITY_TOP_K"`, boundary policy `"STAY_PUT"`, step kind `"FIXED"`: each runs in Python and raises in R (`x_dist_upper`, `x_dist_mixed`, `x_loss_upper`, `x_kind_upper`, `x_rule_upper`, `x_boundary_upper`, `x_step_upper`; 8 cases). By the Stage 6 rule an unlisted difference is P1; the owner may decide the difference is acceptable, since the R error message is clear.
- **Suggested fix:** Pick one rule (exact lowercase, or case-insensitive) for every string argument in both languages, and test an upper-case value in both.
- **Also affects:** S05c-005 (a similar difference for `k`).

### S06b-008 [P1, confirmed] A zero-alternative profile works in Python and fails in R
- **Where:** r/R/voting_rules.R:42, :117, :197, :258, :328 (`names(scores) <- paste0("alt", seq_along(scores))`), r/R/profile.R:64-66 (`export`), r/src/profile.c (export of an empty profile); python/src/socialchoicelab/_profile.py (`export`).
- **What:** `profile_build_spatial` accepts an empty alternatives vector in both languages (S03b-009, S02c-007). What happens next differs.
- **Failure scenario:** `$S6B/t_empty_alts.py` and `t_empty_alts.R`, 4 voters and no alternatives: `export()` returns an empty (4, 0) array in Python and fails in R with "scs_profile_export_rankings: null pointer argument". `plurality_scores` and `borda_scores` return empty arrays in Python and fail in R with the raw message "'names' attribute [1] must be the same length as the vector [0]". `get_ranking`, `pareto_set`, `borda_ranking` and `plurality_one_winner` behave the same in both languages. Because S03b-009 will make the C API reject zero alternatives, this difference disappears with that fix; until then it is a P1 difference by the Stage 6 rule.
- **Suggested fix:** Fix S03b-009, then add one test in each language that a zero-alternative profile raises the same error.
- **Also affects:** S03b-009.

### S06b-009 [P2, confirmed] For many public functions no assertion looks at the value, and some are never called
- **Where:** the whole slice. Evidence: `$S6B/mut_py.py`, `mut_r.R` with `mut_r_driver.py` (results in `mut_py.json`, `mut_r.json`), call counts in `py_calls.json` and `r_calls.tsv`.
- **What:** I corrupted the return value of each of 85 public functions and methods in turn (operator "shift": numbers plus 1, booleans negated, strings changed; operator "reverse": vector and matrix order reversed) and ran the unchanged tests. A target is "unasserted" when no test fails under any operator that applies to it.
  - Python, 39 unasserted: `antiplurality_all_winners`, `antiplurality_one_winner`, `antiplurality_scores`, `approval_all_winners_spatial`, `approval_all_winners_topk`, `approval_scores_spatial`, `approval_scores_topk`, `borda_all_winners`, `borda_one_winner`, `condorcet_winner_2d`, `convex_hull_2d`, `copeland_scores_2d`, `copeland_winner_2d`, `has_condorcet_winner_2d`, `has_condorcet_winner_profile`, `is_condorcet_consistent`, `is_majority_consistent`, `is_pareto_efficient`, `majority_prefers_2d`, `pareto_set`, `plurality_all_winners`, `plurality_one_winner`, `scoring_rule_all_winners`, `scoring_rule_one_winner`, `scs_version`, `uncovered_set_2d`, `uncovered_set_boundary_2d`, `weighted_majority_prefers_2d`, `Profile.export`, `StreamManager.normal`, `StreamManager.uniform_int`, `StreamManager.uniform_choice`, `Winset.bbox`, `Winset.boundary`, `CompetitionTrace.final_positions`, `CompetitionTrace.round_seat_shares`, `CompetitionTrace.strategy_kinds`, `CompetitionExperiment.mean_final_seat_shares`, `CompetitionExperiment.run_termination_reasons`.
  - R, 16 unasserted: `approval_all_winners_spatial`, `approval_all_winners_topk`, `convex_hull_2d`, `core_2d`, `scs_version`, `uncovered_set_boundary_2d`, `weighted_majority_prefers_2d`, `StreamManager$normal`, `StreamManager$bernoulli`, `StreamManager$uniform_int`, `StreamManager$uniform_choice`, `Winset$is_empty`, `Winset$bbox`, `CompetitionTrace$final_positions`, `CompetitionTrace$round_seat_shares`, `CompetitionExperiment$mean_final_seat_shares`.
  - 13 targets are unasserted in both languages (`approval_all_winners_spatial`, `approval_all_winners_topk`, `convex_hull_2d`, `scs_version`, `uncovered_set_boundary_2d`, `weighted_majority_prefers_2d`, `StreamManager$normal`, `uniform_int`, `uniform_choice`, `Winset$bbox`, `CompetitionTrace$final_positions`, `round_seat_shares`, `CompetitionExperiment$mean_final_seat_shares`).
  - Never called by any test in the slice. R: `approval_all_winners_topk`, `profile_uniform_spatial`, `profile_gaussian_spatial`, `weighted_winset_2d`, `winset_with_veto_2d`, `StreamManager$register`, `$reset_stream`, `$skip`, `$normal`, `$uniform_int`, `$uniform_choice`, `CompetitionTrace$final_positions`, `$round_seat_shares`, `CompetitionExperiment$mean_final_seat_shares`. Python: `antiplurality_all_winners`, `scoring_rule_all_winners`, `StreamManager.reset_stream`, `.skip`, `.normal`, `Winset.difference`, `.symmetric_difference`, `CompetitionTrace.final_positions`, `.round_seat_shares`, `CompetitionExperiment.mean_final_seat_shares`.
  - The full table is in "Mutation sweep" below. The sweep does not prove that a surviving corruption is a real bug; "shift" on a string list and "reverse" on a scalar do nothing and are marked n/a.
- **Failure scenario:** a regression that returns the wrong winner, scores, ranking, hull, pairwise result or boundary from any function above passes the test suite. Examples that I ran against the whole suite: Python `calculate_distance` that ignores `dist_config` (Manhattan treated as Euclidean) and `winset_2d` that ignores `k` (`winset_k_ignored`), `Profile.export` with columns swapped, `pairwise_ranking_from_matrix` that returns 1..n: 0 failing tests each. R `winset_2d` that ignores `k` and `approval_scores_spatial` that ignores the threshold: 0 failing tests each.
- **Suggested fix:** Replace the type and range assertions by known-answer assertions on small hand-computed cases with distinct, tie-free data. Keep the sweep scripts as a check that the new tests fail under corruption.
- **Also affects:** the Findings map statuses "cannot catch".

### S06b-010 [P2, confirmed] Non-Euclidean distances, k-majority and thresholds are never value-tested
- **Where:** all files in the slice.
- **What:** Euclidean distance is the only metric used in a value assertion in Python. R has one Manhattan value (7 for (3, 4)) and a `plot_utility_surface` test. Chebyshev and Minkowski are never run in either language (R only checks their integer codes). `k` is never given a value above 1 in a result test. Approval thresholds are tested for shape only. Random tie-breaks are never exercised successfully with a registered stream.
- **Failure scenario:** the Python mutant that treats every metric as Euclidean (`manhattan_as_euclidean`) and the one that ignores the salience weights (`distance_ignores_weights`) leave all 159 Python tests green; the R mutant `winset_k_ignored` leaves all 136 R tests green. Q2 will change Minkowski at p of 100 or more; today both languages return exactly 1.0 for the distance from the origin to (1, 1) at p = 100, 101, 150 and 1000 (`x_q2_mk*`), and `inf` at p = 99 for coordinates of 1e4 (`calcdist_mk_large_p_big`), with no test.
- **Suggested fix:** Parametrized tests over the four metrics with hand-computed values (3-4-5 triangle gives 5, 7, 4, and 4.4979 for p = 3), `k` from 1 to n on a profile with known pairwise counts, approval thresholds at, below and above a known distance, and a random tie-break with a registered stream and a fixed expected winner.
- **Also affects:** Decision: Q2.

### S06b-011 [P2, confirmed] The shared fixture makes every voter equidistant from two alternatives
- **Where:** r/tests/testthat/test_functions.R:6-7, test_geometry.R:4-5, test_objects.R:5-6, test_voting_social.R:4-5 (`.voters`, `.alts`); python/tests/test_b5.py:35-38, test_b8.py:24-25.
- **What:** Voters at (-1, -1), (1, -1), (1, 1) and alternatives A = (0, 0), B = (2, 0), C = (-2, 0). Voter 1 is at distance 1.414 from A and from C. Voters 2 and 3 are at distance 1.414 from A and from B. Every ranking is decided by the lowest-index tie rule (`$S6B/fixture_ties.py`).
- **Failure scenario:** the data hides tie-handling mistakes. It also sits exactly where two library functions disagree (S02c-002): `pairwise_matrix_2d` says A beats B and C, `copeland_scores_2d` gives (1, 1, -2), and `condorcet_winner_2d` finds none. The tests never compare these. With the alternatives listed in the opposite order, the first choices change from (A, A, A) to (C, B, B). The fixture also makes plurality results trivial: every voter ranks A first, so plurality scores are (3, 0, 0) and a random tie-break always returns A (`t_prof_plurality_one_winner_fixture_rand*`).
- **Suggested fix:** Add a second fixture with distinct distances and an asymmetric configuration (the Stage 5a data: 7 voters, 5 alternatives, no ties), keep the tie fixture for tie tests only, and name each.
- **Also affects:** S02c-002.

### S06b-012 [P2, confirmed] Several assertions pass whatever the function returns
- **Where:** python/tests/test_b5.py:429-434 (`test_condorcet_majority_consistent_agreement`); test_scenarios.R:89 and test_scenarios.py:105 (`status_quo`); test_functions.R:88-93 (`level_set_1d` length 0 to 2); test_b5.py:226-233 (`... or None`); python/tests/test_b8.py (13 uses of `pytest.raises(Exception)`); test_objects.R:166-193 (assertions inside `if (!ws$is_empty())`).
- **What:** (1) The seeded impartial-culture profile (seed 7, 10 voters, 3 alternatives) has no Condorcet winner, so the Python test asserts nothing (`$S6B/t_cond_tests.py`). (2) The scenario tests accept `None` or an array for `status_quo`, so S05c-004 passes. (3) The R `level_set_1d` test accepts an empty result, which is also what S02a-005 returns for invalid input. (4) Python tests use `pytest.raises(Exception)`, which passes for a wrong exception class or an unrelated failure, for example `test_winset_methods_unavailable_after_exit`. (5) Tests with a conditional assertion pass if the condition is false.
- **Failure scenario:** a function that always returns `None` or an empty array passes the tests in items (2), (3) and (5). A different error raised for the wrong reason passes item (4).
- **Suggested fix:** Use inputs that force each branch (a profile with a known Condorcet winner), assert the exact value or exact exception class, and drop the "either value" tolerances after S05c-004 is decided.
- **Also affects:** S05c-004, S02a-005.

### S06b-013 [P2, confirmed] The R and Python suites test different things, and no test compares the two languages
- **Where:** the table "Tests in one language only" below.
- **What:** Of the 56 rows in that table, 16 are tests that exist in Python but not in R and 18 exist in R but not in Python (the rest differ in inputs or expected values). Two examples with consequences: the default-loss tests (S06b-002) and the `profile_from_utility_matrix` tests (S06b-003). The R and Python files do not mirror each other (names, structure, fixture: R groups by area, Python by task label B5 and B8). Only the salience-weight tests are written as a pair, and say so.
- **Failure scenario:** a behaviour fixed in one language and not the other, such as S06b-001, S05a-008 or S06b-007, is invisible to both suites.
- **Suggested fix:** Write the cross-language cases once, as a data file (inputs and expected values from hand calculation), and load it from both test suites. The cases in `$S6B/cases.json` can seed it (6,398 cases, but their expected values must come from independent calculation, not from the library).
- **Also affects:** the parity rule in `.cursor/rules/R-Python-Layer-Parity.mdc`.

### S06b-014 [P2, confirmed] Some tests assert behaviour that owner decisions will change
- **Where:** r/tests/testthat/test_competition.R:16-22, 53-59, 82-90 and python/tests/test_competition.py:15-21, 50-58, 77-85 (no `StreamManager`; Decision: Q7); test_competition.R:115-170 and test_competition.py:115-172 (Decision: Q8); test_voting_social.R:233-250 (Decision: Q28 unanswered); test_voter_sampler.py:75-76 (S05d-004).
- **What:** Q7 says a competition run without a `StreamManager` must fail with a clear error, and its Implies list asks for a test of that error. Six existing tests run without one and expect a result. The `hunter_sticker` tests are already on the Q8 Implies list and are not counted again. The "majority-consistent implies Condorcet-consistent" tests follow the doc that S02c-003 calls backwards; Q28 is unanswered, so this is only flagged.
- **Failure scenario:** after the Q7 fix, six tests fail for a reason that is not a regression, unless the Stage 11 author adds a `StreamManager` to each.
- **Suggested fix:** Update these tests in the same change as the decided work.
- **Also affects:** Q7, Q8, Q28 Implies lists.

### S06b-015 [P3, confirmed] The error text for the same mistake differs between the languages
- **Where:** r/R/*.R and python/src/socialchoicelab/*.py (messages); `$S6B/compare_rows.json`.
- **What:** Of 305 cases where both languages raise an error, 48 have different text beyond the known prefix. Most are fine (each language names its own argument). A few are not end-user messages: R `"subscript out of bounds"` for `competition_run` with no competitors, R `"scs_convex_hull_2d: null pointer argument."` and `"scs_pairwise_matrix_2d: null pointer argument"` for empty input where Python says "n_points must be >= 1 (got 0)", R `"negative length vectors are not allowed"` where Python says `"negative array length"` (neither says which argument), Python `"'NoneType' object has no attribute '_handle'"` for a missing `StreamManager` where R says "Expected a StreamManager object, got NULL". `make_voter_sampler` validates `sd` and `lo`/`hi` at construction in R and at the first draw in Python (both raise, at different times; 8 cases).
- **Failure scenario:** a user sees different, sometimes unhelpful, text for the same mistake.
- **Suggested fix:** Part of the end-user message work; compare messages in the shared cases of S06b-013.
- **Also affects:** none.

### S06b-016 [P3, plausible] Skip guards in the R tests would hide a broken install, and CI would not notice
- **Where:** r/tests/testthat/helper_lib.R:5-12; r/tests/testthat/test_competition.R:118-122; .github/workflows/ci.yml:153-156.
- **What:** `skip_without_lib()` skips a test when `scs_version()` fails at helper load time. 111 of the 136 R tests call it. If it ever applied, those tests would be reported as skipped, and `devtools::check(error_on = 'error')` does not fail on skips. In practice a missing `libscs_api` makes `library(socialchoicelab)` fail first (dynamic loader error), which is a loud failure, so the guard should never apply; I did not demonstrate this by breaking the library. `test_competition.R` redefines `skip_without_lib` halfway through the file with a version that checks `requireNamespace`, which is always true, and the last two tests do not call any guard. Python has no skip in these files.
- **Failure scenario:** none today. A change that makes `scs_version()` fail while the package still loads would turn most R tests into skips and CI would stay green.
- **Suggested fix:** Remove the guard, or make CI fail when any test is skipped (`testthat` reporter or `stop_on_warning`).
- **Also affects:** none.

### S06b-017 [P3, confirmed] Naming, duplication and dead code in the tests
- **Where:** python/tests/test_b5.py, test_b8.py (file names are task labels); r/tests/testthat/test_config.R:56-63 (test named "rejects k='bad'" tests `k = 0L`); test_config.R:65-80 duplicated by test_voting_social.R:36-42 and test_b5.py:442-453 duplicated by test_b8.py:206-214; r/tests/testthat/test_functions.R:254-305 (4 plot tests in a non-plot file); r/tests/testthat/test_package.R; python/tests/test_b5.py:176-179 (comment states a result that the test does not assert).
- **What:** File names say when the test was written, not what it covers; random-without-stream and unknown-tie-break are tested twice in each language; one test name says something else than what it does; the plot tests sit in the wrong file; `test_package.R` asserts a fact that any later test already requires.
- **Failure scenario:** none beyond maintenance cost.
- **Suggested fix:** Rename by area (distance and utility, geometry, voting rules, profiles, winsets, streams, competition, scenarios), merge the duplicates, move the plot tests to the plot files.
- **Also affects:** none.

## Findings map
Status values: `no test` (no test calls the code path), `cannot catch` (a test exists but passes with the bug present; the mutant or probe is named), `wrong-behaviour test` (a test asserts the buggy behaviour), `caught` (a test exists that fails on the bug). Rows that repeat an earlier row say "Same as". Stage 2 and Stage 3 rows are the P0 and P1 findings reachable from the R and Python functions in this slice; Stage 3 findings that only a direct C caller can reach (S03a-002, S03a-004, S03a-005, S03b-002, S03c-003, S03c-004, S03c-005) and findings about code the bindings do not expose (S02b-005, Yolk) are not listed. S02b-004 (Voronoi) and S03a-006's canvas path belong to 6d.

| Earlier finding | Severity | Status | Test name or note |
|---|---|---|---|
| S05a-001 | P0 | cannot catch | R: test_objects.R:119-128 passes a flat vector, so the matrix path is never reached; the same data as a 2x3 matrix still passes while `export()` is wrong (`t_um_test_data.R`). Python has no bug, but its test (test_import.py:213-220, 2x3 array, checks voter 0 only) would also pass a column-major mutant (`util_matrix_column_major`: 0 failing tests). Comparison: 58 R vs Python differences, all on the matrix path. |
| S05a-002 | P0 | no test | test_config.R checks default structure and string codes only. No test passes `NULL`, `numeric(0)` or `NA` into a config. |
| S05a-003 | P0 | cannot catch | test_voting_social.R:157-162 and test_b5.py:387-390 pass the square matrix from `pairwise_matrix_2d` and check only that the result is a permutation. A mutant that ignores the matrix and returns 1..n passes in both languages (`pairwise_ranking_ignores_matrix`: 0 failing tests). No test uses a non-default `n_alts`. |
| S05a-004 | P1 | no test | R: no test gives a vector of the wrong length. Python: only `test_calculate_distance_mismatched_dims_raises` (test_b8.py:163) and `test_scoring_rule_scores_wrong_weight_length_raises`, which check a different guard. |
| S05a-005 | P1 | no test | Every R competition test passes `dist_config` explicitly (`make_dist_config(n_dims = 1L)` or `2L`), so the default is never used. Python tests also always pass it. |
| S05a-006 | P1 | no test | Seeds used are small positive whole numbers (1 to 2026). No negative, fractional, NaN or huge seed. |
| S05a-007 | P1 | no test | R tests never call `uniform_choice`, `uniform_int`, `skip`, `normal` or `reset_stream`. Python calls `uniform_choice("s", 3)` and checks the range only. |
| S05a-008 | P1 | wrong-behaviour test | test_config.R:41 asserts `loss_type` is linear (0L); test_import.py:46-48 asserts it is quadratic. The two tests contradict each other. Which one is wrong is open (S05a-008 question 1). The R `distance_to_utility` tests (u(0) = 0, non-increasing) pass under either default. |
| S05a-009 | P1 | no test | No test compares the two languages; each file uses its own names and order. The tests in the slice call by keyword or use defaults, so a swapped order is invisible (see S05c-003). |
| S05a-010 | P1 | no test | `level_set_to_polygon` is only called with the list returned by `level_set_2d`. |
| S05b-001 | P0 | no test | Same as S05a-002. |
| S05b-002 | P0 | no test | No test uses an empty weights vector or `n_dims = 0`. |
| S05b-003 | P0 | no test | No R test passes a short vector (`ideal`, `weights`, `utilities`, matrix). Comparison probe: `calculate_distance(numeric(0), numeric(0))` kills R (exit 139, `b_calc_empty`) and gives a clean error in Python. |
| S05b-004 | P0 | no test | Every competition test gives positions and headings of the right length. |
| S05b-005 | P1 | no test | Same as S05a-010. |
| S05b-006 | P1 | no test | Same as S05a-006. |
| S05b-007 | P1 | no test | Same as S05a-007. In the comparison `stream_int_wide` (`uniform_choice(n = 2^33)`) returns 4319793140 in Python and 24825844 in R. |
| S05c-001 | P0 | cannot catch | `weighted_majority_prefers_2d` is tested with matching weights and the result is checked for type only (test_functions.R:241-248, test_b5.py:182-185). Mutants `wmaj_ignores_weights` and `wmaj_always_true` leave all tests green in both languages. |
| S05c-002 | P1 | wrong-behaviour test | Same as S05a-008. |
| S05c-003 | P1 | cannot catch | R calls `uncovered_set_boundary_2d(.voters, grid_resolution = 5L)` by keyword (test_geometry.R:105-110); Python calls it with the defaults (test_b5.py:248-251). Python mutant with R's argument order: 0 failing tests. |
| S05c-004 | P1 | cannot catch | Both scenario tests accept either value (test_scenarios.R:89, test_scenarios.py:105). Python mutant returning an empty array for 31 scenarios, and R mutant returning `NULL`: 0 failing tests each. |
| S05d-001 | P0 | cannot catch | Python: test_import.py:160-165 passes matching weights and checks that `is_empty()` is a bool. R: no test calls `weighted_winset_2d` at all (R mutant that removes it: 0 failing tests). Python mutant `wwinset_ignores_weights`: 0 failing tests. |
| S05d-002 | P1 | no test | No test passes a closed `StreamManager` to `competition_run`. |
| S05d-003 | P1 | no test | R tests use flat vectors only; Python tests use flat lists and 1D arrays (and 2D arrays only for competition and utilities). No odd-length, wrong-width or transposed input. See S06b-003. |
| S05d-004 | P1 | cannot catch | test_voter_sampler.py:75-76 reshapes the voters (`voters.reshape(-1, 2)`) before `competition_run`, so the documented direct call is never made. The R test passes the voters directly. |
| S05d-005 | P1 | no test | Same as S05a-009. |
| S03a-001 | P1 | no test | No test makes a winset factory fail, and no test can see a leak. |
| S03a-003 | P1 | no test | Same as S05a-010 (the Python dict path is not tested either). |
| S03a-006 | P1 | no test | `winset_interval_1d` is called by the competition canvas code, not by any test in this slice (belongs to 6d). |
| S03b-001 | P0 | no test | No test passes an unregistered stream name with `tie_break = "random"`. A test that did would abort the test process today (exit 134). |
| S03b-003 | P1 | no test | `uncovered_set_2d` tests check non-empty and range only (test_geometry.R:87-99, test_b5.py:241-245). The comparison confirms both languages return `[0, 0]` for duplicate alternatives (`t_uncovered_set_2d_dupalts`). |
| S03b-004 | P1 | no test | `core_2d` tests check the structure of the result on three voters with coordinates of size 1 (test_geometry.R:68-81, test_b5.py:231-233). |
| S03b-005 | P1 | no test | Seeded tests compare two runs of the same code (test_objects.R:18-23, test_b8.py:75-87); no stored expected value exists. Q4's Implies already lists the golden-value test, so this is decided work. |
| S03b-006 | P1 | cannot catch | R: test_voting_social.R:227-231 tests R's own range check, which already works. Python: no test (`is_condorcet_consistent(p, 99)` returns False, `is_majority_consistent(p, 99)` returns True, confirmed in the comparison). The bug is in the C++ core and no test in either language reaches it. |
| S03c-001 | P1 | no test | No competition test uses NaN or Inf. |
| S03c-002 | P1 | no test | No test sets a step or termination value to NaN or Inf. |
| S02a-001 | P0 | caught (test exists and fails on the bug) | test_geometry.R:191-200 and test_b8.py:337-344 (the comment cites the review finding) assert the circle radius for weights 2 and 0.5. |
| S02b-001 | P0 | caught (test exists and fails on the bug) | test_geometry.R:202-210 and test_b8.py:346-351 assert the winset size for weights 2 and 0.5. |
| S02b-003 | P0 | caught (test exists and fails on the bug) | test_geometry.R:212-217 and test_b8.py:353-356 assert the exact end-user message for a zero weight. Only `winset_2d` is tested; the comparison shows `core_2d`, `uncovered_set_boundary_2d`, `weighted_winset_2d`, `winset_with_veto_2d`, `level_set_2d` and `ic_polygon_2d` give the same message in both languages. |
| S02b-002 | P0 | no test | `core_2d` has no known-answer test. The comparison shows `core_2d` returns (0, 0) in both languages for voters near Plott symmetry with a rotation of 0.03, 0.01 and 0.003 radians (`x_plott2_core_*`). |
| S02a-002 | P1 | no test | The experiment test (seed 2026) uses stickers, so run seeds do not matter. |
| S02a-003 | P1 | no test | No test calls any function with Minkowski order p of 100 or more. In the comparison `calculate_distance` with p = 100, 101, 150, 1000 returns exactly 1.0 for the point (1, 1) in both languages. |
| S02a-004 | P1 | no test | Indifference-curve tests use linear or quadratic loss only. |
| S02a-005 | P1 | cannot catch | test_functions.R:88-93 accepts a result of length 0 to 2; test_b5.py:102-105 checks only that the result is a 1D array. A mutant that returns an empty array for every input would pass R's test. |
| S02b-006 | P1 | cannot catch | Type-only tests (see S05c-001). Comparison probe `x_q6_wmaj_half`: two voters, weights 1 and 1, one prefers each point; `weighted_majority_prefers_2d` is TRUE in both languages, `majority_prefers_2d` is FALSE. |
| S02c-002 | P1 | cannot catch | Permutation-only tests (see S05a-003). The shared fixture shows the disagreement: `pairwise_matrix_2d` says A beats B and C, `copeland_scores_2d` gives (1, 1, -2) and `condorcet_winner_2d` gives none (`fixture_ties.py`). |
| S02c-003 | P1 | wrong-behaviour test | test_voting_social.R:233-250 asserts 'majority-consistent implies Condorcet-consistent', the relation the doc states and S02c-003 calls backwards. Q28 is unanswered, so this is open. The Python counterpart (test_b5.py:429-434) asserts nothing: the seeded profile has no Condorcet winner, so the `if` branch never runs. |
| S02c-004 | P1 | cannot catch | R test asserts R's range check (test_voting_social.R:227-231). Python: no test; the comparison confirms Python accepts index -1 and 99. |
| S02d-001 | P1 | no test | No test in the slice runs an Aggregator (R coverage over the whole R suite: the `aggregator` branch of `competition_run` is uncovered). |
| S02d-002 | P1 | no test | No test uses `share_delta_proportional`. |
| S02d-003 | P1 | no test | No test uses the `reflect` boundary policy. |
| S02d-004 | P1 | no test | No test sets `stop_on_cycle`. |
| S02d-005 | P1 | no test | Hunters run in 2D (test_voter_sampler.R:58-82) but only the class and round count are checked. The Q4 golden-value test is decided work. |
| S02d-006 | P1 | wrong-behaviour test | Three R tests and three Python tests run `competition_run` or `competition_run_experiment` without a `StreamManager` and expect a result (test_competition.R:16-22, 53-59, 82-90; test_competition.py:15-21, 50-58, 77-85). Q7 says such a run must fail. |

Totals over the 54 rows: 35 no test, 12 cannot catch, 4 wrong-behaviour test, 3 caught. 51 rows are not caught by any test. Stage 11 should plan new tests for all of them; the rows marked `wrong-behaviour test` also need the old test changed. S06b-001 is a fifth wrong-behaviour test.

## Tests in one language only
"R" and "Python" say whether the test exists. Rows are tests that exist in only one language, or whose inputs or expected values differ. Tests that have a counterpart with the same inputs and expectations in the other language are not listed; the full name lists are in `$S6B/r_test_names.txt` and `py_test_names.txt`.

| Test | R | Python | Note |
|---|---|---|---|
| make_dist_config defaults | yes (test_config.R:4-12): integer code 0L, weights c(1,1), n_weights 2 | yes (test_import.py:35-38): string "euclidean", weights None | Differs: the two objects have different shapes, so the expected values cannot match. Not a parity test. |
| make_dist_config integer codes for the four distance types | yes (test_config.R:14-19) | no | R-only: the integer codes are internal to R. Python keeps strings. |
| make_dist_config custom weights, `n_dims` when weights is NULL | yes (test_config.R:25-35) | no | R-only. Python has no test that `salience_weights` is stored or that unit weights are filled in. |
| make_loss_config defaults | yes: linear, sensitivity 1 (test_config.R:37-43) | yes: quadratic (test_import.py:46-48) | Differs: see S06b-002. |
| make_loss_config integer codes for the four loss types | yes (test_config.R:45-50) | no | R-only. |
| `k` rejected when invalid | yes: `copeland_scores_2d(k = 0L)` (test_config.R:56-63); the test name says `k='bad'` | no | R-only. Python has `approval_scores_topk(k=0)` only (test_b8.py:216), a different function and check. |
| `calculate_distance` with Manhattan distance | yes: 7 for (3,4) (test_functions.R:36-40) | no | R-only. Python has no Manhattan value test (mutant `manhattan_as_euclidean`: 0 failing tests). |
| `calculate_distance` is non-negative | yes | no | R-only; weak. |
| `calculate_distance` with points of different length raises | no | yes (test_b8.py:163) | Python-only. R does not raise (S05a-004). |
| `distance_to_utility` at 0 and non-increasing | yes (2 tests) | yes (1 test: monotone) | R-only: `u(0) = 0`, which holds under both defaults. |
| `normalize_utility` value in [0, 1] | yes (test_functions.R:76-82) | no | R-only. |
| `level_set_1d` result | yes: length 0 to 2 | yes: 1D array | Differs: R accepts an empty result (see S06b-012). |
| `convex_hull_2d` | yes: 4 rows, 2 columns | yes: shape (4, 2) | Same input, same expectation. |
| `majority_prefers_2d` clearly dominant point wins | yes: expects TRUE (test_functions.R:194-197) | no: type only (test_b5.py:176-179), the comment states a result that is not asserted | R-only value assertion. |
| `pairwise_matrix_2d` entries in {-1, 0, 1} and dimnames | yes (2 tests) | no | R-only (dimnames are an R feature). Python has the shape, dtype, diagonal and antisymmetry checks in both test_b5.py and test_b8.py. |
| `has_condorcet_winner_2d` agrees with `condorcet_winner_2d` | yes (test_geometry.R:53-62) | no | R-only. |
| `geometric_mean_2d` raises for non-positive input, message checked | yes: error only | yes: message must contain "strictly positive" | Differs: Python checks the message. |
| `marginal_median_2d`, `centroid_2d`, `geometric_mean_2d` return type | yes: named list | yes: tuple of length 2 | Python-only tests: 3 "returns tuple" type checks. Values are tested in both. |
| `plot_utility_surface` (4 tests) | yes (test_functions.R:254-305) | in test_plots.py | Plot test inside a non-plot file; belongs to 6c. |
| StreamManager: creates, factory `stream_manager()` | yes (2 tests) | implicit | R-only explicit tests. |
| StreamManager `bernoulli` | yes: type only | yes: p = 0 gives False, p = 1 gives True | Differs: Python asserts values. |
| StreamManager `uniform_int`, `uniform_choice` | no | yes: range only (test_import.py:60-65, 92-95) | Python-only. R never calls them (S05a-007). |
| StreamManager `normal`, `skip`, `reset_stream` | no | no | Neither language (R also never calls `register`; Python calls it in 3 tests). |
| Wrong object type passed (not a StreamManager, Profile or Winset) | yes (3 tests) | no | R-only. Python's `draw_voters_wrong_sampler_type_raises` is the only similar test. |
| Context manager and use after close | no | yes (test_b8.py:40-68, 5 tests) | Python-only. R has no `close()` (S05a-011). |
| Unregistered stream name raises | no | yes (test_b8.py:221-225, any exception) | Python-only. The same typo aborts the process when `tie_break = "random"` is used (S03b-001). |
| Different seeds give different profiles | no | yes (test_b8.py:96-102) | Python-only. R mutant that ignores the seed in `StreamManager$new`: only 1 test fails, `reset_all`. |
| Same seed gives the same impartial-culture and uniform-spatial profile | no | yes (test_b8.py:75-87) | Python-only. R tests reproducibility of single draws and of `draw_voters` only. |
| `profile_uniform_spatial`, `profile_gaussian_spatial` dims | no | yes (test_import.py:230-243) | Python-only. R never calls them (no R test at all). |
| Profile `get_ranking` | yes: 1-based permutation, out-of-range error | yes: shape, dtype, `IndexError` | Index base differs by design. |
| Profile `export` | yes: dimnames | yes: shape and dtype | Language style; neither checks values. |
| `profile_from_utility_matrix` | yes: flat vector, 2 voters x 3 alternatives, checks first choices | yes: 2D array, 2 x 3, checks voter 0 only | Differs: R never passes a matrix (S06b-003). |
| Index base "zero-based" tests (5 tests) | no | yes (test_b8.py:298-324) | Python-only; R tests check 1-based ranges inline. |
| Winset values: non-empty, empty for four symmetric voters, `contains` True and False | no: types only, assertions guarded by `if (!ws$is_empty())` | yes (test_import.py:106-130) | Python-only value tests. The 8 R `Winset` tests in test_objects.R assert no value; test_geometry.R:202-210 asserts two `contains` results. |
| Winset `bbox` and `boundary` | yes: conditional on non-empty | yes: key set and shape | Same intent, different strictness. |
| Winset `difference`, `symmetric_difference` | yes: class only (test_objects.R:203-214) | no | R-only. No Python test anywhere (`_winset.py` lines 220-225 and 234-239 are uncovered by the whole suite). |
| `weighted_winset_2d`, `winset_with_veto_2d` | no | yes: `is_empty()` is a bool (test_import.py:160-169) | Python-only; type only. |
| `*_one_winner` is one of `*_all_winners` (plurality, Borda, anti-plurality, scoring rule) | yes (4 tests) | no | R-only; a weak relation. |
| `approval_scores_topk` k = n equal scores, k = 1 equals plurality scores | yes (test_voting_social.R:128-139) | no (shape only) | R-only; the only value-level voting-rule tests. |
| `approval_all_winners_topk` | no | yes: non-empty | Python-only. |
| `antiplurality_all_winners`, `scoring_rule_all_winners` | yes (inside the `one_winner` tests) | no | Python never calls them. |
| `rank_by_scores` | yes: scores (1.5, 0.5, 2.0), top is alternative 3 | yes: scores (3, 1, 2), top is alternative 0 | Differs: different inputs; both pass for either tie rule. |
| `approval_scores_spatial` threshold | 1.5 | 2.0 | Differs: both check type or shape only. |
| `uncovered_set_boundary_2d` | yes: `grid_resolution = 5L` | yes: defaults (grid 15) | Differs: neither would notice the swapped argument order (S05c-003). |
| Index out of range for `is_condorcet_consistent` / `is_majority_consistent` | yes (R range check) | no | R-only; Python has no check (S02c-004). |
| Pareto out of range | yes (R) | yes (test_b8.py:187-190) | Same. |
| Zero-voter and zero-alternative inputs | no | yes: `winset_2d([])`, `profile_impartial_culture(0, 3)`, `(5, 0)` (test_b8.py:167-180) | Python-only; any exception passes. |
| `scs_version` structure | yes | yes | Same. Neither compares the library version with the package version (Q11). |
| Package import and exception classes | yes: `isNamespaceLoaded` (test_package.R) | yes: version string, exception hierarchy (test_import.py:17-28) | R test is trivial; Python-only hierarchy test. |
| Scenario voter names | no (count only) | yes (test_scenarios.py:124-130) | Python-only; R checks `length(voter_names)`. |
| `make_voter_sampler` rejects bad `sd`, `lo >= hi` | yes (test_voter_sampler.R:19-27) | no | R-only. Python validates at draw time, not at construction (S06b-015). |
| `make_voter_sampler` unknown kind | no (`match.arg` error not tested) | yes (test_voter_sampler.py:29-31) | Python-only. |
| `draw_voters` range and size | 30 voters in [-1, 1]; 50 Gaussian voters | 200 voters in [-1, 1]; 50 Gaussian voters | Differs: sizes only. |
| `draw_voters` output used in `competition_run` | yes: passed directly | yes: reshaped with `.reshape(-1, 2)` first | Differs: Python applies the workaround (S05d-004). |
| `competition_run` round arguments | 1-based | 0-based | By design. |
| `competition_run` multi-register regression (3 names) | no | yes (test_b8.py:231-291, 4 tests) | Python-only; covers a cffi lifetime bug that R cannot have. |

## Behaviour comparison
Method: `gen_cases.py` writes `cases.json` (6,398 cases; canonical argument names). `run_py.py` and `run_r.R` run each case in its language through a per-function adapter (R indices converted to 0-based, `NA` and `None` both written as null, arrays written row-major). `compare.py` reads both outputs. Thirty-eight of the cases (the ones that can crash a process or run long: empty vectors, huge coordinates, weighted winsets, wrong-length vectors) ran one per process through `run_iso.py` with a 90 s limit; two of them crashed (`b_calc_empty` in R only, `b_ws_huge_coords` in both, the last one is S03a-007). Twenty more near-Plott probes for Q5 were run separately (`cases2.json`, ids `x_plott2_*`). Data: three asymmetric data sets (7 voters with 5 alternatives from Stage 5a, 9 with 4, 13 with 6, tie-free), 15 distance configurations (Euclidean, Manhattan, Chebyshev, Minkowski p = 1, 1.5, 3, 7, 50, 99, 100, 200, and four weighted), 8 loss configurations. Ties: nine tie configurations including the test fixture, duplicate voters, duplicate alternatives, collinear and symmetric voters, one voter, all voters equal, cyclic and all-equal utility matrices, co-located competitors.

| Category | Cases | Same result | Both raise an error | Different status | Different value | Crash |
|---|---|---|---|---|---|---|
| Asymmetric, no ties | 3,543 | 3,430 | 33 | 1 | 79 | 0 |
| Exact ties | 2,437 | 2,401 | 12 | 0 | 24 | 0 |
| Bad input | 418 | 109 | 261 | 42 | 4 | 2 |

The 33 "both raise" cases on asymmetric data are `draw_voters` with `n_dims` other than 2 (documented: only 2 is supported; 12 cases) and Gaussian loss with a utility level below its minimum (same message in both; 21 cases). The 12 on tie data are `core_2d` with a single voter ("need at least 2 voter ideals"). The 109 bad-input cases where both succeed include `one voter`, `one alternative`, collinear and duplicate hull points, `distance_to_utility(-1)`, odd-length vectors (S05b-014), a zero weight in `copeland_*`, `pairwise_matrix_2d` and `profile_build_spatial` (accepted by design, Q18), `uniform_real(-1e308, 1e308)` (S03c-007) and competition with zero seats or zero rounds.

Differences (each case counted once; "known" means a Stage 5 or Stage 3 finding):

| Difference | Cases | Status |
|---|---|---|
| R `run_final_positions()` array layout | 10 | New: S06b-001 |
| R reads utility matrices column by column | 58 | Known: S05a-001 (and S06b-003) |
| String arguments in another case | 8 | New: S06b-007 |
| Zero-alternative profile | 1 (plus 3 calls in `t_empty_alts`) | New: S06b-008 |
| `load_scenario` `status_quo` `None` or `NULL` against empty | 31 | Known: S05c-004 |
| Default loss and threshold | 5 | Known: S05a-008, S05c-002 |
| Negative `k` accepted by Python | 7 | Known: S03a-012, S05c-005 |
| Index range of `is_condorcet_consistent` and `is_majority_consistent` | 4 | Known: S02c-004 |
| Seeds (-1, 2^64, negative `skip`, `master_seed`) | 5 | Known: S05a-006 |
| Bare-string `StreamManager` names | 3 | Known: S05c-008 |
| `uniform_choice(n = 2^33)` | 1 | Known: S05a-007 |
| `calculate_distance` and `profile_from_utility_matrix` with wrong lengths, competition kinds length | 5 | Known: S05a-004 |
| `pairwise_ranking_from_matrix` with a non-square matrix | 1 | Known: S05a-003 |
| Default `dist_config` of `competition_run` on 2D data | 1 | Known: S05a-005 |
| `hunter_sticker` in `competition_run_experiment` | 1 | Known: Q8 |
| `make_voter_sampler` validation time | 8 | New, P3: S06b-015 |
| `calculate_distance(numeric(0), numeric(0))` | 1 (R crash) | Known family: S05b-003 |

Two notes. The centrality functions return a tuple in Python and a named list in R; compared as pairs, the values are equal. The probe `x_trace_idx` asks both languages for rounds -1, 0, 3, 4 and 99 of a 4-round trace: both raise for the same 15 of 25 requests and return equal values for the rest (the case shows as different only because the error class names differ).

Q-probes (same in both languages; none is tested): Q2, Minkowski p = 100 and above returns the Chebyshev value; Q5, a voter at the status quo plus two antipodal pairs, one voter rotated by delta, gives an empty winset at delta = 0.03 with 64 samples, 0.01 with 256 and 0.003 with 1,024, and `core_2d` returns (0, 0) for every delta while the true winset is non-empty for delta above 0 (`x_plott2_*`); Q6, weighted majority with exactly half the weight returns TRUE; Q7, competition without a `StreamManager` runs with stickers and aggregators (`comp_nostream`); Q18, zero weights give the same clear message in both languages for `winset_2d`, `weighted_winset_2d`, `winset_with_veto_2d`, `core_2d`, `uncovered_set_boundary_2d`, `level_set_2d`, `ic_polygon_2d`.

Stage 5a's battery compared 139 values; this comparison covers 86,414 values in 5,940 cases.

## Mutation sweep
Each row corrupts the return value of one function or method (shift: numbers plus 1, booleans negated, strings changed; reverse: order reversed) and runs the unchanged tests of the slice. The number is the count of failing tests (0 means the corruption went unnoticed). "n/a" means the operator does nothing for that return type (reverse on a scalar, shift on a list of strings). Scripts: `mutplug.py`, `mut_py.py` (Python); `mut_r.R`, `mut_r_driver.py` (R).

| Function or method | R shift | R reverse | Python shift | Python reverse |
|---|---|---|---|---|
| `CompetitionExperiment.dims` | 1 | 0 | 1 | 1 |
| `CompetitionExperiment.mean_final_seat_shares` | 0 | 0 | 0 | 0 |
| `CompetitionExperiment.mean_final_vote_shares` | 1 | 1 | 1 | 1 |
| `CompetitionExperiment.run_final_positions` | 1 | 0 | 1 | 0 |
| `CompetitionExperiment.run_final_seat_shares` | 1 | 0 | 1 | 0 |
| `CompetitionExperiment.run_final_vote_shares` | 1 | 0 | 1 | 0 |
| `CompetitionExperiment.run_round_counts` | 1 | 0 | 1 | 0 |
| `CompetitionExperiment.run_terminated_early_flags` | 1 | 1 | 1 | 1 |
| `CompetitionExperiment.run_termination_reasons` | 1 | 0 | n/a | 0 |
| `CompetitionExperiment.summary` | 1 | n/a | 1 | n/a |
| `CompetitionTrace.dims` | 2 | 0 | 5 | 2 |
| `CompetitionTrace.final_positions` | 0 | 0 | 0 | 0 |
| `CompetitionTrace.final_seat_shares` | 1 | 1 | 1 | 1 |
| `CompetitionTrace.final_vote_shares` | 1 | 1 | 1 | 1 |
| `CompetitionTrace.round_positions` | 1 | 2 | 1 | 2 |
| `CompetitionTrace.round_seat_shares` | 0 | 0 | 0 | 0 |
| `CompetitionTrace.round_seat_totals` | 2 | 2 | 2 | 2 |
| `CompetitionTrace.round_vote_shares` | 1 | 1 | 1 | 1 |
| `CompetitionTrace.round_vote_totals` | 1 | 1 | 1 | 1 |
| `CompetitionTrace.strategy_kinds` | 1 | 0 | n/a | 0 |
| `CompetitionTrace.termination` | 1 | n/a | 1 | n/a |
| `Profile.dims` | 3 | 0 | 14 | 6 |
| `Profile.export` | 1 | 1 | 0 | 0 |
| `Profile.get_ranking` | 2 | 1 | 3 | 1 |
| `StreamManager.bernoulli` | 0 | n/a | 1 | n/a |
| `StreamManager.normal` | 0 | n/a | 0 | n/a |
| `StreamManager.uniform_choice` | 0 | n/a | 0 | n/a |
| `StreamManager.uniform_int` | 0 | n/a | 0 | n/a |
| `StreamManager.uniform_real` | 1 | n/a | 1 | n/a |
| `Winset.bbox` | 0 | 0 | 0 | 0 |
| `Winset.boundary` | 1 | 0 | 0 | 0 |
| `Winset.contains` | 1 | n/a | 3 | n/a |
| `Winset.is_empty` | 0 | n/a | 4 | n/a |
| `antiplurality_all_winners` | 1 | 0 | 0 | 0 |
| `antiplurality_one_winner` | 1 | n/a | 0 | n/a |
| `antiplurality_scores` | 1 | 0 | 0 | 0 |
| `approval_all_winners_spatial` | 0 | 0 | 0 | 0 |
| `approval_all_winners_topk` | 0 | 0 | 0 | 0 |
| `approval_scores_spatial` | 1 | 0 | 0 | 0 |
| `approval_scores_topk` | 1 | 1 | 0 | 0 |
| `borda_all_winners` | 1 | 0 | 0 | 0 |
| `borda_one_winner` | 1 | n/a | 0 | n/a |
| `borda_ranking` | 1 | 0 | 2 | 0 |
| `borda_scores` | 2 | 2 | 1 | 1 |
| `calculate_distance` | 5 | n/a | 4 | n/a |
| `centroid_2d` | 2 | 0 | 2 | 1 |
| `condorcet_winner_2d` | 2 | n/a | 0 | n/a |
| `condorcet_winner_profile` | 2 | n/a | 1 | n/a |
| `convex_hull_2d` | 0 | 0 | 0 | 0 |
| `copeland_scores_2d` | 1 | 1 | 0 | 0 |
| `copeland_winner_2d` | 1 | n/a | 0 | n/a |
| `core_2d` | 0 | 0 | 1 | 1 |
| `distance_to_utility` | 4 | n/a | 3 | n/a |
| `draw_voters` | 1 | 0 | 1 | 0 |
| `geometric_mean_2d` | 1 | 0 | 1 | 1 |
| `has_condorcet_winner_2d` | 1 | n/a | 0 | n/a |
| `has_condorcet_winner_profile` | 1 | n/a | 0 | n/a |
| `ic_interval_1d` | 1 | 1 | 1 | 1 |
| `ic_polygon_2d` | 2 | 2 | 3 | 3 |
| `is_condorcet_consistent` | 1 | n/a | 0 | n/a |
| `is_majority_consistent` | 2 | n/a | 0 | n/a |
| `is_pareto_efficient` | 1 | n/a | 0 | n/a |
| `level_set_1d` | 1 | 1 | 1 | 1 |
| `level_set_2d` | 4 | 0 | 3 | 3 |
| `level_set_polygon_2d` | 1 | 1 | 1 | 1 |
| `level_set_to_polygon` | 2 | 2 | 2 | 2 |
| `list_scenarios` | 2 | 1 | n/a | 1 |
| `load_scenario` | 6 | 2 | 5 | 4 |
| `majority_prefers_2d` | 1 | n/a | 0 | n/a |
| `marginal_median_2d` | 2 | 0 | 2 | 0 |
| `normalize_utility` | 2 | n/a | 1 | n/a |
| `pairwise_matrix_2d` | 4 | 3 | 1 | 1 |
| `pairwise_ranking_from_matrix` | 1 | 0 | 1 | 0 |
| `pareto_set` | 2 | 0 | 0 | 0 |
| `plurality_all_winners` | 2 | 0 | 0 | 0 |
| `plurality_one_winner` | 1 | n/a | 0 | n/a |
| `plurality_scores` | 2 | 2 | 1 | 0 |
| `rank_by_scores` | 1 | 1 | 2 | 2 |
| `scoring_rule_all_winners` | 1 | 0 | 0 | 0 |
| `scoring_rule_one_winner` | 1 | n/a | 0 | n/a |
| `scoring_rule_scores` | 1 | 1 | 1 | 1 |
| `scs_version` | 0 | n/a | 0 | n/a |
| `uncovered_set_2d` | 1 | 0 | 0 | 0 |
| `uncovered_set_boundary_2d` | 0 | 0 | 0 | 0 |
| `weighted_majority_prefers_2d` | 0 | n/a | 0 | n/a |

## Open questions
1. S06b-007: should both languages accept any spelling of a string argument (Python today) or only the lowercase spelling (R today)? The answer also decides the 8 cases above.
2. S06b-002 and S05a-008: which default loss and threshold? The two tests will be rewritten after that decision, not before.
3. S06b-013: should the cross-language cases live in one shared data file loaded by both suites? That is a Stage 11 design choice.
4. The weighted-winset comparison used small integer weights (1 to 3) because real-valued weights do not finish (Q6). Until Q6 is implemented, the two languages cannot be compared on weights such as 1.37 or 2.5; nothing in R or Python limits the weights.

## Out-of-slice notes
- `r/tests/testthat/test_functions.R:254-305` holds four `plot_utility_surface` tests (Stage 7 and 6c). `python/tests/test_compound_api_interactive.py:38` calls `pytest.skip` when the native library is unavailable (6c).
- Stage 5d wrote that R's `profile_from_utility_matrix` handles a matrix correctly; the comparison shows it does not (S05a-001 is right). S05a-001 explains the passing R test through ties; the test actually passes a flat vector, so ties are not the reason (see S06b-003).
- Stage 5b's contract says all matrices returned by the R glue are transposed; `run_final_positions` is the exception (S06b-001).
- `uncovered_set_boundary_2d` with `grid_resolution = 60` takes 32 s in both languages (S03b-011, no upper limit); `weighted_winset_2d` with seven real-valued weights does not finish (Q6). The comparison avoided both.
- `winset_2d` with coordinates of 1e150 crashes both languages (exit 139, `b_ws_huge_coords`); this is S03a-007, already known.
- Heart and Yolk: no remaining code, test or doc in the files of this slice.
