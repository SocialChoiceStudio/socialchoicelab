# Stage 10 check of stage_04f_c_api_tests_ii.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 7

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S04f-001 | P1 | CONFIRMED | P1 | Both Yolk tests use symmetric inputs; library gives r=3.18 where my own search gives 2.594, tests still pass |
| S04f-002 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No test for unregistered stream (process aborts, signal 6) and no random tie-break success test; gap is real, severity is for a missing test |
| S04f-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Duplicate alternatives return idx [0,0]; the only tests use one result at index 0 |
| S04f-004 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Out-of-range indices return OK; the two predicate tests are identical in effect; cycle profile separates them (cc=1, mc=0) |
| S04f-005 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No zero, negative or huge count tests; probes crash or mislead as stated |
| S04f-006 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No scale test; Yolk gives NaN with rc=0 at m=1e4 |
| S04f-007 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Seeded generator tests check dims and range only, no same-seed or golden values |

Common method. Probe program: `$S10/work/s04f_c_api_tests_ii/probe.cpp`, built with `$CXX_HELPER --capi --nomain`, each case in a forked child. Output: run `./probe`. Independent Yolk check: `lp3.py` (own numpy code; scipy is not installed, so it uses a pattern search over the limiting median lines instead of an LP). The existing tests were run: `$BUILD/test_c_api` on the Yolk, UncoveredSet, CondorcetProfile, Plurality and Profile suites: 32 pass. So the tests pass today on the buggy library, which is the claim.
Severity note for all but S04f-001: the rubric lists "untested branch" as P2. The underlying bugs (S03b-001 to 006, S02b-002) carry their own severity; a missing test for them is a derived finding. I did not decide if they should be lower than P2.

### S04f-001 [P1] Yolk tests cannot detect that the solver returns the centroid
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_c_api.cpp:1911-1941 (same lines as in the report)
- **How I tried to refute it:**
  - Read both tests: equilateral triangle and three collinear voters. Both have the centroid as the true centre by symmetry. Tolerance 0.05.
  - Ran the library on two asymmetric 5-voter profiles. Centre is exactly the centroid (5,2) and (4,3.4).
  - Computed the expected value without the library: for odd n, the limiting median lines are lines through two voters with (n-3)/2 and (n-1)/2 voters strictly on the sides; minimise the largest |n.x - c|. Pattern search, not copied from the reviewer.
- **Independent check:** `probe` prints `yolk_asym c=(5,2) r=3.17999`, `yolk_asym2 c=(4,3.4) r=1.96061`. `$PY lp3.py` prints centre (5, 3.1065) r 2.5936 and centre (4.694, 3.306) r 1.6520. Both match the report's LP rows.
- **Differences from the report:** none
- **Duplicates and related:** S02b-002 (cause), S03b-004 is a different Yolk bug.
- **Note for the fix plan:** add the two asymmetric profiles with these expected values; tighten tolerances.

### S04f-002 [P1] No test for unregistered-stream abort or random tie-break success
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:2640-2650, 3030-3037; SCS_TIEBREAK_RANDOM appears only at lines 2646, 3034, 3240, 3242 (grep).
- **How I tried to refute it:**
  - grep for SCS_TIEBREAK_RANDOM: the first two uses pass a null manager, the other two compare enum values. No real-manager call anywhere in the range.
  - Ran a real manager with a registered name list and an unregistered name.
  - Checked that the abort is real and not a harness effect.
- **Independent check:** `probe` prints `terminating due to uncaught exception of type std::invalid_argument: StreamManager: stream name not in registered set (typo?): "typo"` and `unreg: KILLED signal 6`.
- **Differences from the report:** none. The claim that a test written today would kill the whole test binary is right (signal 6).
- **Duplicates and related:** S03b-001 (cause, P0).
- **Note for the fix plan:** the test must land with the S03b-001 fix.

### S04f-003 [P1] No test for duplicate alternatives in the uncovered set
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:2072-2106
- **How I tried to refute it:**
  - Read the three tests: one profile, one result at index 0.
  - Ran alternatives (1,1) (1,1) (3,3) with three voters near (1,1).
- **Independent check:** `probe` prints `dup rc=0 n=2 idx=[0,0]`. Two alternatives are reported, both as index 0.
- **Differences from the report:** none
- **Duplicates and related:** S03b-003 (cause).
- **Note for the fix plan:** wait for the owner choice (accept with correct indices, or reject).

### S04f-004 [P1] No test for out-of-range indices in the Condorcet predicates; the pair cannot tell them apart
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:3185-3221
- **How I tried to refute it:**
  - Read both tests: same profile, same indices 0 and 1, same expected 1 and 0. Swapping the two functions would pass.
  - Ran indices 2, -1, 999 on both, and on the pareto function for comparison.
  - Ran the cycle profile from line 3169 on both predicates.
- **Independent check:** `probe`: `cc idx=999 rc=0 out=0`, `mc idx=-1 rc=0 out=1`, `pareto idx=999 rc=1`. Cycle: `cycle alt 0..2 cc=1 mc=0`. The two predicates differ only on the cycle.
- **Differences from the report:** none
- **Duplicates and related:** S03b-006, S02c-004 (cause); S02c-003 (direction of the consistent predicate).
- **Note for the fix plan:** whether cc=1 on a cycle is correct depends on Q28 (unanswered); the out-of-range part is not.

### S04f-005 [P1] No test of zero, negative or overflowing counts
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp ranges named in the report; I did not re-measure the coverage line numbers.
- **How I tried to refute it:**
  - Reran four of the report's probes with my own code.
  - Looked for any count of 0 or below in the range tests (reading): none found in the suites I read (Condorcet, UncoveredSet, Profile, VoterSampler).
- **Independent check:** `probe`: `cnt1: KILLED signal 11` (n_alts=-1073741825); `cnt2 rc=2 msg=vector` (INTERNAL, message does not name the argument); `cnt3 rc=0 found=1 win=0` (zero voters); `cnt4 handle=0x...` (n_alts=0 gives a live handle).
- **Differences from the report:** none
- **Duplicates and related:** S03b-002, S03b-009 (cause).
- **Note for the fix plan:** one table-driven test with the shared count helper.

### S04f-006 [P1] No Yolk test at realistic coordinate scales
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:1911-1963
- **How I tried to refute it:**
  - Read the Yolk tests: coordinates 0 to 2. No scaling.
  - Scaled the asymmetric profile by 1, 1e4, 1e7.
- **Independent check:** `probe`: `m=1 c=(5,2) r=3.17999`; `m=10000 rc=0 c=(nan,nan) r=0`; `m=1e+07 rc=0 c=(nan,nan) r=0`.
- **Differences from the report:** none. The report's statement that it fails at 1e4 is right. I did not run `scs_core_2d`.
- **Duplicates and related:** S03b-004 (cause).
- **Note for the fix plan:** scale-invariance test at 1e-3, 1, 1e4, 1e8.

### S04f-007 [P1] Seeded tests assert no values
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_c_api.cpp:2328-2446
- **How I tried to refute it:**
  - Listed every assertion in ImpartialCulture, UniformSpatial, GaussianSpatial and VoterSampler tests: return code, dims, range -1..1, finiteness, null-argument errors. No comparison of two runs, no golden values, no permutation check.
  - A mutation (swapping the x and y draws) was not built; by reading, no assertion looks at coordinate values, so it would pass.
- **Independent check:** by reading, lines 2328-2446 as above.
- **Differences from the report:** none. Q4 golden tests may live outside this range; I did not search for them.
- **Duplicates and related:** S03b-005, SCP-004 (cause); Q4 is decided work.
- **Note for the fix plan:** build the tests with the Q4 golden-value work, not before.
