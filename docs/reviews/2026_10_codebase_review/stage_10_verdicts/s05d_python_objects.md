# Stage 10 check of stage_05d_python_objects.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 5

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S05d-001 | P0 | CONFIRMED | P0 | A one-element weights array with 5 voters is read past its end; garbage values named in the error. |
| S05d-002 | P1 | CONFIRMED | P1 | A closed StreamManager gives a trace equal to the no-manager run, with no error. |
| S05d-003 | P1 | CONFIRMED | P1 | Odd length, 3-column and transposed arrays are accepted and give wrong profiles. |
| S05d-004 | P1 | CONFIRMED | P1 | draw_voters output is rejected by competition_run, against its own docstring. |
| S05d-005 | P1 | CONFIRMED | P1 | Signatures differ between R and Python as listed. |

Scripts and outputs are in /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s05d_python_objects/ (t2.py, t4.py, t6.py and their outputs; r1.R).

### S05d-001 [P0] weighted_winset_2d reads weights past its end
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** python/src/socialchoicelab/_winset.py:349-357; C side src/c_api/scs_api.cpp:1431 and :1448 (`validate_finite_doubles(weights, n_voters,...)`, `std::vector<double> w(weights, weights + n_voters)`). No weights-length argument exists.
- **How I tried to refute it:**
  - Looked for a length check in Python or in the C function: none; n_voters comes only from voter_ideals_xy.
  - Passed `w = np.array([1,-1,1,1,1.])[:1]` (one weight, value 1.0) with 5 voters. The call fails with "all weights must be positive (weight[1] = -1.000000)". The caller never passed a second weight, so the C code read the neighbouring memory.
  - A bare list `[3.0]` with 5 voters gave "weight[1] = 0.000000" (garbage read).
  - A view `big[:1]` returned a normal winset with no error, as the report says. My points did not separate the winset of big[:1], big[:5] and all-ones (all gave the same box), so I rely on the error-message run above for the over-read, not on the report's box comparison.
- **Independent check:** t4.py, t4.out: `ERR scs_weighted_winset_2d failed: weighted_winset_2d: all weights must be positive (weight[1] = -1.000000).`
- **Differences from the report:** none that matter. The R 120 s hang was not rerun. Q6 will replace this function; the check is still needed in whichever version survives.
- **Duplicates and related:** S05a-004 and S05b-003 (R side of the same missing length check; S05b-003 states the C-boundary cause). S02b mentions weights length at stage_02b_geometry.md:558.
- **Note for the fix plan:** Add a weights-length argument to the C function and check it; check in both bindings.

### S05d-002 [P1] Closed StreamManager treated as no manager
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/_competition.py:593; _stream_manager.py:290 (`_handle()` returns `self._ptr`, NULL after `_destroy()`).
- **How I tried to refute it:**
  - Checked whether `_handle` or `competition_run` guards against a closed manager: no.
  - Ran two aggregators, fixed step 0.1, jitter 0.5, 5 rounds, 30 voters, with a live manager and with a destroyed manager.
  - The closed-manager trace equals the jitter 0.0 no-manager trace exactly, and differs from the live-manager trace.
- **Independent check:** t6.py, t6.out: `closed returns; equals jitter0 nomgr: True equals live: False`.
- **Differences from the report:** none. (I used "aggregator", not the report's strategy; same result.)
- **Duplicates and related:** S02d-006 and Q7 (a manager becoming mandatory removes the silent path).
- **Note for the fix plan:** Raise a clear error for a closed manager in `competition_run`; Q7 covers the None case.

### S05d-003 [P1] Coordinate arrays not checked for shape or parity
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** _profile.py:185-186; _voting_rules.py:426-427, 469-470; _winset.py:302, 351, 400, 408; _types.py:260-263.
- **How I tried to refute it:**
  - Looked for ndim, shape or parity checks on the path: none.
  - `profile_build_spatial([0,0,2,0,-2], voters)` returns a profile with 2 alternatives; the right array gives 3.
  - A (2,3) array gives 3 alternatives, no error. The transposed (2,n) version of the same 3 points gives rankings [[2,0,1],[0,2,1],[2,0,1]] against [[0,1,2],[0,1,2],[1,0,2]] for the (n,2) array.
  - R matrix claim: I confirmed the R signature only; I did not rerun the column-major matrix case.
- **Independent check:** t2.py, t2.out (rows `ok`, `odd`, `T`, `3col`).
- **Differences from the report:** none found in the Python part. R matrix part not re-run.
- **Duplicates and related:** S05a-004 (R side, no length checks), S05b-003.
- **Note for the fix plan:** One shared helper for the (n, 2) shape check in both languages.

### S05d-004 [P1] draw_voters output rejected by competition_run
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** _profile.py:459-462 (docstring); _competition.py:162-175 (`_as_position_array`), :575.
- **How I tried to refute it:**
  - Looked for an `n_dims` path from `competition_run`: the call at :575 passes none, and no argument exists.
  - Ran the documented pipeline: `draw_voters(20, make_voter_sampler("gaussian"), sm, "voters")` returns shape (40,), and `competition_run(P, ["sticker","sticker"], V, dist_config=D2)` raises `ValueError('Flat position arrays require an explicit n_dims.')`. `V.reshape(-1,2)` runs and gives dims (10, 2, 2).
- **Independent check:** t6.py, t6.out.
- **Differences from the report:** none. It is an error, not a wrong number, so P1 is the lower end of the range.
- **Duplicates and related:** S05d-007 (same flat-vector limitation); S05a-005 (R side default dimension).
- **Note for the fix plan:** Accept flat voter arrays in competition_run (take n_dims from dist_config) or fix the docstring.

### S05d-005 [P1] Argument names and order differ between R and Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python signatures (`inspect.signature`) and R `args()` output.
- **How I tried to refute it:** Checked owner_questions.md for a decision that allows different signatures: none found. Printed both signatures: `weighted_winset_2d` R `(status_quo, voter_ideals, weights, threshold, dist_config, n_samples)` against Python `(status_quo_x, status_quo_y, voter_ideals_xy, weights, dist_config, threshold, num_samples)`; `winset_2d` R has `k="simple"`, Python `k=-1`; `profile_uniform_spatial` R `(n_voters, n_alts, lo, hi, dist_config, stream_manager, stream_name)` against Python `(n_voters, n_alts, stream_manager, stream_name, lo, hi, dist_config)`; `profile_build_spatial` R `voter_ideals`, Python `voter_ideals_xy`.
- **Independent check:** commands run in the shell (R `args()` and Python `inspect.signature`); see output above in this file.
- **Differences from the report:** none. The other six functions were not re-listed.
- **Duplicates and related:** S05a-009 (R side), S06a-002 (inventory, states positional order for weighted_winset_2d and winset_with_veto_2d).
- **Note for the fix plan:** Handled by the Stage 6 inventory; pick one signature per function.
