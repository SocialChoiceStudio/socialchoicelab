# Stage 10 check of stage_05c_python_infra.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 4

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S05c-001 | P0 | CONFIRMED | P0 | Short weights array is read past its end; wrong answer or exit 138 |
| S05c-002 | P1 | CONFIRMED | P1 | R and Python defaults differ; depends on unanswered Q62 |
| S05c-003 | P1 | CONFIRMED | P1 | k and grid_resolution swapped between R and Python |
| S05c-004 | P1 | CONFIRMED | P1 | status_quo None in Python, FALSE for is.null in R |

### S05c-001 [P0] weighted_majority_prefers_2d weights length
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** python/src/socialchoicelab/_functions.py:597-609; src/c_api/scs_api.cpp:1300-1345 (C function has no weights length argument; it checks finiteness of n_voters weights and copies n_voters doubles).
- **How I tried to refute it:**
  - Looked for a length check in Python or C: none. The core check "weights must have the same length" is applied after the copy, on a vector the C layer already sized to n_voters, so it cannot catch this.
  - Ran 5 voters with ones(5), ones(4), ones(2), ones(1): results False, True, False, then an error for ones(1) (NaN read past the array). Same inputs, different answers, so the result depends on memory past the array.
  - Put a one-element float64 array at the end of a mapped page with a protected page after it: process exit code 138 (SIGBUS).
- **Independent check:** /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s05c_python_infra/t1.py and t3.py (run with $PY -I). Output "5 False / 4 True / 2 False / 1 SCSInvalidArgumentError weights: non-finite value at index 2"; t3.py prints "calling" then rc=138.
- **Differences from the report:** Values for the short arrays differ in detail (ones(1) gave a NaN error here, not the "positive" error), which is expected for unspecified memory. Nothing else.
- **Duplicates and related:** R binding has the same flaw (not run here; same C function). S03h-001 is related.
- **Note for the fix plan:** Check len(weights) == n_voters in both bindings, or add n_weights to the C function.

### S05c-002 [P1] Default loss differs between R and Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/_types.py:98-102 (quadratic, threshold 1.0); r/R/utils.R:87-91 (linear, threshold 0.0).
- **How I tried to refute it:**
  - Looked for an owner decision making the difference intended: Q62 in owner_questions.md asks exactly this and is unanswered, so the behaviour is an open question, not allowed.
  - Ran both languages: Python distance_to_utility(2) = -4.0, R = -2; R make_loss_config()$threshold = 0.
- **Independent check:** t1.py and t2.R in the work folder.
- **Differences from the report:** none. Marked as depending on open question Q62; the parity break is real either way.
- **Duplicates and related:** S05a-008, S09d-003 (named in Q62).
- **Note for the fix plan:** Wait for the Q62 answer, then set one default in both.

### S05c-003 [P1] uncovered_set_boundary_2d argument order
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/_geometry.py:303-308 (k, grid_resolution); r/R/geometry.R:187-190 (grid_resolution, k).
- **How I tried to refute it:**
  - Checked for keyword-only markers or an owner decision: none found.
  - Ran the call (voters, config, 3) with 5 voters: Python gives 6 x 2 (k=3), R gives 1 x 2 (grid 3).
- **Independent check:** t1.py and t2.R, lines "(6, 2)" and "[1] 1 2".
- **Differences from the report:** none.
- **Duplicates and related:** none found.
- **Note for the fix plan:** Use the C API order in Python and make both keyword-only.

### S05c-004 [P1] load_scenario status_quo
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/scenarios.py:98-102; r/R/scenarios.R:87.
- **How I tried to refute it:**
  - Checked whether R's documented "or NULL" is met: R is.null(load_scenario("square_four")$status_quo) is FALSE; Python gives None.
  - Did not re-count the 31 of 34; only checked square_four. The cause (empty JSON object) is the same for all files with an empty object.
- **Independent check:** t1.py prints None; t2.R prints "[1] FALSE".
- **Differences from the report:** none. Severity P1 is generous for a small mismatch but it is a parity break in a documented return value; kept.
- **Duplicates and related:** none found.
- **Note for the fix plan:** Return NULL in R for an empty value; add an all-field parity test.
