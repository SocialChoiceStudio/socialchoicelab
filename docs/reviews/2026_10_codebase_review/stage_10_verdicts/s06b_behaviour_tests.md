# Stage 10 check of stage_06b_behaviour_tests.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 8

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S06b-001 | P0 | CONFIRMED | P0 | R run_final_positions() returns the C-order buffer as a column-major array; the R test asserts the wrong layout. |
| S06b-002 | P1 | CONFIRMED | P1 | R and Python defaults and their config tests contradict; the choice is open (Q62). |
| S06b-003 | P1 | CONFIRMED | P1 | R reads matrices column by column; no R test passes a matrix. |
| S06b-004 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Malformed-input tests are missing for the named functions; this is a test gap, not a defect. |
| S06b-005 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Weighted functions are only type-checked; R never calls two of them; a test gap. |
| S06b-006 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No R or Python test runs Aggregator, Predator or other engine options; the C++ suite does. |
| S06b-007 | P1 | CONFIRMED | P1 | Python lower-cases string arguments; R rejects upper case. |
| S06b-008 | P1 | CONFIRMED | P1 | A zero-alternative profile works in Python and fails in R. |

### S06b-001 [P0] R `run_final_positions()` returns the array in the wrong layout
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** r/src/competition.c:736-763 (buffer passed straight to R with dim c(num_runs, n_competitors, n_dims)); the C API writes `(run * n_competitors + c) * n_dims + d` at src/c_api/scs_api.cpp:4733-4740. The test is r/tests/testthat/test_competition.R:109-111. Lines unchanged from the report.
- **How I tried to refute it:**
  - Checked the C API order: it is run-major, then competitor, then dimension. R arrays are column-major, and the glue does no reordering (the sibling vote-share and seat-share glue does).
  - Ran three non-moving stickers at (0.1,0.2), (0.3,0.4), (0.5,0.6), two runs. Stickers cannot move, so every run must give the same positions. R gave `a[1,,1] = 0.1 0.3 0.5` and `a[2,,1] = 0.2 0.4 0.6`.
  - Ran the existing 1D test case (stickers at 0 and 3, 3 runs). The R output is `[0,3],[3,0],[0,3]` per run, so run 2 shows competitor 1 at 3. That is impossible. The test's expected `array(c(0,3,0,3,0,3), dim=c(3,2,1))` equals this wrong output, so the test passes today and pins the bug.
  - Looked for a reason the result could be right (documented layout, a caller that fixes it): the doc says run x competitor x dimension; no R code calls the method.
- **Independent check:** `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s06b_behaviour_tests/a1.R` and `a2.R` (Rscript). Decisive lines: `[1] 0.1 0.3 0.5` / `[1] 0.2 0.4 0.6` for a[1,,1] and a[2,,1]; and `identical(...c(0,3,0,3,0,3))` is TRUE with rows `0 3 / 3 0 / 0 3`.
- **Differences from the report:** none. The report's "correct array is c(0,0,0,3,3,3)" is right.
- **Duplicates and related:** S03h-005 and S03c (the layout of the C buffer is documented, same layout, not the R defect). The R glue defect itself appears only here.
- **Note for the fix plan:** Copy with the same index mapping as the vote shares (or `aperm`), fix the test expectation, add a 2D multi-run test.

### S06b-002 [P1] The default-loss tests in R and Python contradict each other
- **Verdict:** CONFIRMED
- **Severity after check:** P1 (the intended default is an open question, Q62; the difference itself is a real R/Python break)
- **Where it is now:** r/tests/testthat/test_config.R:37-43 (`loss_type` 0L, linear); python/tests/test_import.py:46-48 (quadratic). Python default at python/src/socialchoicelab/_types.py:98 and :149.
- **How I tried to refute it:**
  - Ran both defaults. R: `loss_type` 0, `distance_to_utility(2)` = -2, `normalize_utility(-1,4)` = 0.75. Python: quadratic, -4.0, 0.9375.
  - Looked for an owner decision that makes one default correct. owner_questions.md Q62 (default loss) is unanswered, so neither default is a defect on its own.
- **Independent check:** `work/s06b_behaviour_tests/b.R`, `b.py`; output as above.
- **Differences from the report:** none in numbers. The report does not name Q62, which is the open question that covers this.
- **Duplicates and related:** S05a-008, S05c-002, S09d-003, Q62.
- **Note for the fix plan:** Wait for Q62, then keep one config test per language plus a cross-language value test.

### S06b-003 [P1] R tests never pass a matrix, and R reads matrices column by column
- **Verdict:** CONFIRMED
- **Severity after check:** P1 (the underlying matrix defect is reachable wrong output; the test gap alone would be P2)
- **Where it is now:** r/R/profile.R:127-132 (`as.double(utilities)`), r/R/geometry.R:218, :238, r/R/functions.R:278 and others.
- **How I tried to refute it:**
  - The documented example of `profile_from_utility_matrix` passes a matrix, so matrix input is promised. Ran 3 voters, utilities (1,2),(2,1),(1,5) as a matrix: R exports rankings voter1 (2,1), voter2 (1,2), voter3 (2,1), while the flat row-major vector gives the correct ones (first choices 2,1,2). Wrong with no error.
  - Passed a 5-point matrix to `centroid_2d`, `marginal_median_2d`, `convex_hull_2d`: the matrix result differs from the flat row-major result (centroid (1.6,1.6) vs (1.8,1.4); hull of the matrix returns the wrong points).
  - Grepped r/tests/testthat for matrix inputs: every point or utility argument is a `c(...)` vector (test_objects.R:123 passes a flat vector). `matrix(` appears only for return-value checks and plot inputs.
- **Independent check:** `work/s06b_behaviour_tests/c.R`. Decisive: first export differs from the second; centroid `1.6 1.6` vs `1.8 1.4`.
- **Differences from the report:** I ran 3 of the 10 point-taking functions plus the utility matrix, not all 12. The "58 R/Python differences" count was not rerun.
- **Duplicates and related:** S05a-001, S05d-003.
- **Note for the fix plan:** Fix the glue (S05a-001), then add matrix tests in both languages.

### S06b-004 [P1] No test passes malformed input to the functions where Stage 5 found crashes
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** whole slice.
- **How I tried to refute it:**
  - Searched `expect_error` and `pytest.raises`: some malformed-input tests exist (empty vectors for median, centroid, geometric mean; unknown strings; out-of-range ranking index). None covers the functions the finding lists (zero-length config values, mismatched lengths, NA, bad seeds, stream-name typo, non-finite competition input). So the claim is right for those functions, but "no test passes malformed input" overstates it.
  - Ran examples: R `calculate_distance(numeric(0), numeric(0))` exits 139; Python raises `SCSInvalidArgumentError`. Python `StreamManager` with seed -1 or 2^64 raises `OverflowError`; R accepts both and returns a StreamManager.
- **Independent check:** `work/s06b_behaviour_tests/f1.R`, `f1.py`, `f2.R`. Decisive: `exit=139`, `OverflowError`, R class `StreamManager`.
- **Differences from the report:** severity. A missing test is a P2 ("untested branch") in the rubric. The crashes themselves are real but belong to the Stage 3 and 5 findings, which are rated on their own.
- **Duplicates and related:** S05a-002 to -007, S05b-001 to -007, S03b-001.
- **Note for the fix plan:** Write the malformed-input tests together with the Stage 11 fixes.

### S06b-005 [P1] The weighted functions are never value-tested
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/tests/testthat/test_functions.R:241-248; python/tests/test_b5.py:182-185; python/tests/test_import.py:160-169.
- **How I tried to refute it:**
  - Read all tests naming the three functions: R tests `weighted_majority_prefers_2d` for type and length only; R never calls `weighted_winset_2d` or `winset_with_veto_2d` (both are exported, NAMESPACE:90, :92); Python checks only `isinstance(..., bool)`. So the claim holds.
  - C++ unit tests (test_winset*.cpp, test_c_api.cpp) mention the weighted functions, so the value logic has some coverage below the bindings.
  - Ran the half-split case: voters at 0 and 10, weights (1,1): `weighted_majority_prefers_2d` TRUE in R and Python, `majority_prefers_2d` FALSE. Confirms the semantic difference (Q6).
- **Independent check:** `work/s06b_behaviour_tests/e.R`, `e.py`; output TRUE / FALSE.
- **Differences from the report:** severity (test gap, with C++ coverage underneath). I did not run the mutants.
- **Duplicates and related:** S05c-001, S05d-001, S02b-006, Q6.
- **Note for the fix plan:** Write known-answer tests after Q6 is implemented.

### S06b-006 [P1] The tests run a 1D sticker and a 2D hunter and nothing else of the engine
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/tests/testthat/test_competition.R, test_voter_sampler.R; python/tests/test_competition.py, test_voter_sampler.py.
- **How I tried to refute it:**
  - Grepped all of r/tests and python/tests for aggregator and predator: no matches at all (not only in the slice). Step kind is `fixed` everywhere; no jitter, boundary policy, seat rule, objective or stop rule other than the defaults and `stop_on_convergence`.
  - Checked that the engine is tested elsewhere: tests/unit/test_competition_engine.cpp and test_competition_strategies.cpp cover Aggregator and Predator. The gap is in binding tests only.
- **Independent check:** by reading; the grep above (`grep -rli "aggregator\|predator" r/tests python/tests` returned nothing).
- **Differences from the report:** severity. Binding-level test gap with C++ coverage is P2. The report's coverage and the 133-run comparison were not rerun.
- **Duplicates and related:** S02d-001 to -006, S03c-001, -002, S04e (C API test gaps).
- **Note for the fix plan:** Add one small known-answer run per strategy and option, in both languages.

### S06b-007 [P1] R and Python accept different spellings of string arguments
- **Verdict:** CONFIRMED
- **Severity after check:** P1 (the owner may accept it; no owner decision covers it)
- **Where it is now:** Python `.lower()` at python/src/socialchoicelab/_voting_rules.py:49, _types.py, _competition.py:103, :130, :133, :136, :155. R exact-match in make_dist_config, make_loss_config, make_competition_* and the tie_break check.
- **How I tried to refute it:**
  - Ran upper-case values in both. Python accepts `"EUCLIDEAN"`, `"Manhattan"`, `"LINEAR"`, `tie_break="SMALLEST_INDEX"`, step kind `"FIXED"`. R raises for each: `unknown distance_type 'EUCLIDEAN'`, `unknown loss_type 'LINEAR'`, `tie_break must be "random" or "smallest_index"`, `unknown kind 'FIXED'`, `unknown boundary_policy 'STAY_PUT'`, and `unknown strategy kind 'STICKER'` in `competition_run`.
  - Looked for an owner decision that makes this acceptable: none found among Q1 to Q18.
- **Independent check:** `work/s06b_behaviour_tests/g.R`, `g.py`, `h.R`; output as listed.
- **Differences from the report:** none material. R error messages are clear, so the harm is small.
- **Duplicates and related:** S05c-005 (a similar difference for `k`).
- **Note for the fix plan:** Pick one rule for all string arguments and test an upper-case value in both languages.

### S06b-008 [P1] A zero-alternative profile works in Python and fails in R
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/voting_rules.R (`names(scores) <- paste0("alt", seq_along(scores))`), r/R/profile.R export; python/src/socialchoicelab/_profile.py.
- **How I tried to refute it:**
  - Built a profile with 4 voters and no alternatives in both. Both build it (R dims: 4 voters, 0 alts). Python: `export()` shape (4, 0), `plurality_scores` and `borda_scores` return empty. R: `export()` fails with "scs_profile_export_rankings: null pointer argument"; both score functions fail with "'names' attribute [1] must be the same length as the vector [0]".
  - Checked whether the fix would remove the difference: S03b-009 (rated P2 in Stage 3b) covers rejecting zero counts at the C API. If the C API rejects it, the difference disappears, as the report says.
- **Independent check:** `work/s06b_behaviour_tests/i.R`, `i.py`; output as above.
- **Differences from the report:** none.
- **Duplicates and related:** S03b-009, S02c-007.
- **Note for the fix plan:** Fix S03b-009, then one test per language for the error.
