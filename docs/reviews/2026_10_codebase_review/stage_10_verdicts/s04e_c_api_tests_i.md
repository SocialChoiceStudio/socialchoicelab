# Stage 10 check of stage_04e_c_api_tests_i.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 6

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S04e-001 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No test passes overflow counts; hull, Voronoi size and pairwise calls each crash (exit 139). The gap is real; the bugs are S03a-004, S03a-005, SCP-003. |
| S04e-002 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No test passes core-rejected input to a winset factory; 3 calls with k=99 leak 2,640 bytes (880 each). CI has no leak check. |
| S04e-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No test passes an unknown enum; loss_type=99 returns rc 0 and quadratic utility -4. |
| S04e-004 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No competition or 1D-winset test uses NaN or Inf; winset_interval_1d with a NaN voter returns rc 0, [1, 3]. |
| S04e-005 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No test gives to_polygon a bad vertex count or strategy_kinds a short or null buffer; n_vertices=6 returns rc 0, n=6. |
| S04e-006 | P1 | DECIDED | P2 | Tests use threshold 0.5 on odd counts; at exact half both directions return 1. Q6 "Implies" already lists the needed tests. |

Why the severity change for 001 to 005: each finding is about a missing test. Its underlying bug is a separate Stage 3 finding that carries the P1 or P0 weight, and the fix plan for that bug will add the test. The rubric puts "untested branch" at P2.

### S04e-001 [P1] No test can catch the count-overflow bugs
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:1245, :1387, :1739 (the same tests; the file now has 3,671 lines, slice is lines 1 to 1910). Code: src/c_api/scs_api.cpp:1129 (`n_points * 2` before the `n_points < 1` check), :1246 (`n_alts * n_alts`), :1787 (`n_sites * 2`), :529 (`n_competitors * n_dims`).
- **How I tried to refute it:**
  - Searched the whole test file for large or negative counts (1073741, 65536, INT_MAX): none. The tests use 0 and small counts only.
  - Called the three entry points myself with the finding's counts. All three crashed.
  - Did not run `competition_run` with an overflowing count; the finding lists it, and I only read line 529.
- **Independent check:** `$S10/work/s04e_c_api_tests_i/probe.cpp`, output in `probe_out.txt`: `hull` (n_points = -1073741825), `vor` (n_sites = -1073741825) and `pw` (n_alts = 65536, out_len = 0) each end with "exit 139".
- **Differences from the report:** none on the facts. Severity moves to P2 because the gap is derived from the S03 bugs.
- **Duplicates and related:** S03a-004, S03a-005, SCP-003, S03c-004 state the cause. S04e-018 is related.
- **Note for the fix plan:** add the overflow tests in the same change that fixes S03a-004, S03a-005, SCP-003 and S03c-004.

### S04e-002 [P1] No test exercises the failing-factory leak path
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:1864, :1874, :1890 (winset factory error tests; none passes core-rejected input). .github/workflows/ci.yml runs ctest only; I found no `leaks`, ASan or LSan step.
- **How I tried to refute it:**
  - Looked for a test with a bad `k` or other core-rejected input in the three factories: only null voters, which is rejected before allocation.
  - Called `scs_winset_2d` with k = 99 and 3 voters three times: it returns NULL with "majority: k must be in [1, n] (got k=99, n=3)".
  - Ran that under `leaks --atExit`: 30 leaks, 2,640 bytes total, so 880 bytes per call.
- **Independent check:** `probe w2dk` run under `leaks --atExit -- ./probe w2dk`; last line "30 leaks for 2640 total leaked bytes".
- **Differences from the report:** none.
- **Duplicates and related:** S03a-001 states the cause. S04e-017 (no sanitizer in CI) is related.
- **Note for the fix plan:** add a loop test over rejected inputs and a leak check in CI with the S03a-001 fix.

### S04e-003 [P1] No test passes an unknown enum value
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** whole test file. The only casts to enum types are equality checks of constants (lines 399 to 401, 3240, 3241).
- **How I tried to refute it:**
  - Grepped for enum casts and out-of-range values: none passed to any function.
  - Called `scs_distance_to_utility(2.0, loss_type = 99)`: rc 0, u = -4 (quadratic with sensitivity 1). No error.
  - Seat rule, boundary policy and objective were not run by me; the Stage 3 finding covers them.
- **Independent check:** `probe loss` in `probe_out.txt`: "rc=0 u=-4".
- **Differences from the report:** none.
- **Duplicates and related:** S03a-002, S03c-003, S03h-002.
- **Note for the fix plan:** add out-of-range enum tests with the S03a-002 and S03c-003 fixes.

### S04e-004 [P1] No test covers non-finite values in competition and 1D winset entry points
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:787 to 951, :1762 to 1798. The 4f group `CApi_NonFiniteInput` (lines 3613 to 3671) covers winset contains-point and Voronoi only. Code: scs_api.cpp:4132 area (`scs_competition_run` calls `validate_finite_doubles`); `scs_competition_run_experiment` at :4436 has no such call in its first 125 lines.
- **How I tried to refute it:**
  - Searched the whole file for a NaN or Inf in a competition or `winset_interval_1d` call: none.
  - Ran `scs_winset_interval_1d` with voters (NaN, 2, 3), seat 1: rc 0, interval [1, 3]. Not an error.
  - For `run_experiment` I read the code only; I did not run it.
- **Independent check:** `probe w1d` in `probe_out.txt`: "rc=0 1 3".
- **Differences from the report:** none.
- **Duplicates and related:** S03c-001, S03c-002, S03a-006.
- **Note for the fix plan:** add the table-driven NaN/Inf test with the S03c-001 and S03c-002 fixes.

### S04e-005 [P1] `scs_level_set_to_polygon` and `scs_competition_trace_strategy_kinds` untested for the inputs that break them
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:436 to 456 (valid 4 vertices), :881 to 887 (correct buffer). Code: scs_api.cpp, `scs_competition_trace_strategy_kinds`: short buffer returns SCS_ERROR_INVALID_ARGUMENT (1, not BUFFER_TOO_SMALL 3), and `out_kinds` is written with no null check.
- **How I tried to refute it:**
  - Searched the file: every `to_polygon` call uses a valid level set; `strategy_kinds` is called once.
  - Ran `to_polygon` with a polygon level set of `n_vertices = 6`: rc 0, n = 6.
  - Read `strategy_kinds`: no null check on `out_kinds`, so a null buffer with n > 0 writes through null. I did not run it (it needs a competition trace).
- **Independent check:** `probe poly6` in `probe_out.txt`: "rc=0 n=6". Code read for the other half.
- **Differences from the report:** none.
- **Duplicates and related:** S03a-003, S03c-005.
- **Note for the fix plan:** add the tests with the S03a-003 and S03c-005 fixes.

### S04e-006 [P1] Weighted-majority tests use 0.5 as "simple" and cannot catch S03h-001
- **Verdict:** DECIDED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:1400 to 1432. Decision: Q6 (owner_questions.md, "Implies": tests for the 1 / 1 / 2.004 near-quota case and the equal-weight even split).
- **How I tried to refute it:**
  - Read both tests: odd voter counts (3), far from the quota, threshold 0.5. The comment at :1419 says the test ignores the odd/even distinction.
  - `UniformWeightsMatchesSimpleMajority` does not check either return code; it compares two outputs. I ran the same call shape: both return -9 sentinel when rc is non-zero, so the equality would pass on two failures. The claim holds.
  - Ran two equal voters at (0,0) and (1,0), threshold 0.5: A over B gives rc 0, out 1; B over A gives rc 0, out 1. Both sides win at exactly half.
- **Independent check:** `probe wmaj` in `probe_out.txt`: "0 1 | 0 1".
- **Differences from the report:** The near-quota and even-split tests are already listed by Q6, so this is decided work. The only new instance is the ignored return codes in `UniformWeightsMatchesSimpleMajority`. I did not rerun the reviewer's mutant.
- **Duplicates and related:** S03h-001 (cause); Q6 covers the fix.
- **Note for the fix plan:** rewrite these two tests with the Q6 sentinel and assert both return codes.
