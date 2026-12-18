# Stage 10 check of stage_04a_core_preference_tests.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 5

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S04a-001 | P1 | CONFIRMED | P1 | With Q2 fix (scaled Minkowski, no cutoff) MinkowskiP100LargeCoordsNoOverflow fails (100.6956 vs 100); the boundary test still passes. |
| S04a-002 | P1 | CONFIRMED | P1 | Mutant where combine_seed ignores the master seed passes all 43 test_prng tests. |
| S04a-003 | P1 | CONFIRMED | P1 | Deleting the p>=100 square branch of level_set_2d: all 14 level-set tests pass. |
| S04a-004 | P1 | CONFIRMED | P1 | Gaussian and Threshold inversion replaced by "return 0": all 14 level-set tests pass; no C API test uses those losses. |
| S04a-005 | P1 | CONFIRMED | P1 | Adding upfront config validation to level_set_1d breaks no test; so no test requires rejection. |

All five are claims that "no test can catch X". I proved each by changing the code in a scratch copy of the headers (`$S10/work/s04a_core_preference_tests/inc*`) and running the existing test file. Tests built with `$CXX_HELPER --include`.

### S04a-001 [P1] Two distance tests lock in the Chebyshev substitution at p >= 100
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_distance_functions.cpp:276-300 (MinkowskiAtChebyshevCutoffBoundary, MinkowskiP100LargeCoordsNoOverflow); distance_functions.h:31, 167.
- **How I tried to refute it:**
  - Wrote the Q2 fix myself (scale by largest weighted term, no cutoff branch; kept the constant so the file compiles) and ran the whole test file.
  - Checked Q2 in owner_questions.md: decision is exact Minkowski at every finite p, so a test asserting Chebyshev at p=100 is wrong.
  - Checked the exact value by hand: 100 * 2^(1/100) = 100.6956.
- **Independent check:** `t_dist` built from inc/. Output: `Which is: 100.69555500567189 / Which is: 100`, `FAILED DistanceFunctionsTest.MinkowskiP100LargeCoordsNoOverflow`, 17 others pass (so MinkowskiAtChebyshevCutoffBoundary passes with and without the cutoff, as reported).
- **Differences from the report:** none. (The report's claim that the boundary test stops compiling once the constant is removed is by reading, I kept the constant.)
- **Duplicates and related:** S04a-013, S04a-006 (same Q2 test work); S00-001.
- **Note for the fix plan:** rewrite both tests with exact values at p = 50, 99, 100, 1000 together with the Q2 change.

### S04a-002 [P1] No test can catch `reset_for_run` seed collisions
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_prng.cpp:418-458; stream_manager.h:261-269 (combine_seed).
- **How I tried to refute it:**
  - Grepped reset_for_run in tests: only test_prng.cpp lines 425-452, all with one master seed.
  - Mutant: combine_seed starts from a constant instead of master_seed, so the master seed has no effect at all.
  - Read combine_seed: master ^ run feeds the hash, so (1,0) and (0,1) give the same input (collision real by reading).
- **Independent check:** `t_prngC`: `[ PASSED ] 43 tests` with the master seed ignored.
- **Differences from the report:** none found.
- **Duplicates and related:** S02a-002 states the cause.
- **Note for the fix plan:** add a test with several master seeds and disjoint run seeds.

### S04a-003 [P1] The p >= 100 square branch of level_set_2d has no test
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_level_set.cpp (only p = 3 Minkowski, line 142-); level_set.h:262-270.
- **How I tried to refute it:**
  - Deleted the branch (mutant A) and ran test_level_set.
  - Grepped the file for Minkowski: only p = 3.
  - Q2 says this branch is to be removed, so a test is required for the replacement.
- **Independent check:** `t_lsA`: 14 tests, all PASSED.
- **Differences from the report:** none.
- **Duplicates and related:** S02a-003 (cause), Q2.
- **Note for the fix plan:** add superellipse-type and vertex-distance tests at p >= 100.

### S04a-004 [P1] No test of a level set or IC with Gaussian or Threshold loss
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_level_set.cpp; level_set.h GAUSSIAN and THRESHOLD cases (about :119-160).
- **How I tried to refute it:**
  - Grepped all unit tests for SCS_LOSS_GAUSSIAN / SCS_LOSS_THRESHOLD in test_c_api.cpp: no match; the only files using level sets are test_level_set.cpp and test_c_api.cpp.
  - Mutant D: both cases return 0.0 at once (inversion destroyed).
- **Independent check:** `t_lsD`: 14 tests PASSED.
- **Differences from the report:** none. I did not re-run the numeric Gaussian examples (6.0036 vs 6); the claim here is only the missing test.
- **Duplicates and related:** S02a-004, S02a-007, S02a-019 (causes).
- **Note for the fix plan:** round-trip tests per loss type.

### S04a-005 [P1] No test that level_set_1d rejects an invalid loss configuration
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_level_set.cpp:34-73; level_set.h:296-302 (catch returns {}).
- **How I tried to refute it:**
  - First tried the naive fix (rethrow in the catch). That fails EmptyWhenLevelUnreachable, because an unreachable level and an invalid config throw the same exception. This does not refute the finding: it shows the finding's point that the existing test cannot separate them, and that the fix needs upfront validation.
  - Mutant B: upfront check of finite level, positive finite sensitivity and a known loss type, then the old code unchanged.
- **Independent check:** `t_lsB`: 14 tests PASSED with validation added. So no test requires rejection.
- **Differences from the report:** none. Suggested fix needs the validation to run before the catch; rethrowing alone would break a correct test.
- **Duplicates and related:** S02a-005.
- **Note for the fix plan:** validate loss config first, then keep {} only for an unreachable level.
