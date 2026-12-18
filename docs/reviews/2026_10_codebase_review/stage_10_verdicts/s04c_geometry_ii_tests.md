# Stage 10 check of stage_04c_geometry_ii_tests.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 2

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S04c-001 | P1 | CONFIRMED | P1 | With the solver step set to zero, test_yolk, test_geometry_integration and test_uncovered_set all still pass; the real code gives r=1.3333, hand answer is r=1. |
| S04c-002 | P1 | CONFIRMED | P1 | No Yolk test uses even n (non-collinear) or k above simple majority with n>3; reflecting the voters changes the radius for n=6 and 8. |

### S04c-001 [P1] No Yolk test can catch S02b-002 (solver never leaves the centroid)
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_yolk.cpp:313-381 (Yolk2d tests); tests/unit/test_geometry_integration.cpp:283-305; tests/unit/test_uncovered_set.cpp:325. Code under test: include/socialchoicelab/geometry/yolk.h:459 (step size). Same lines as the report.
- **How I tried to refute it:**
  - Built my own mutant: a copy of the headers where line 459 is `double step = 0.0;`, so the solver cannot move from the centroid. Compiled the three unchanged repo test files against it. All pass: 32/32, 32/32, 16/16 (`mut.out`).
  - Checked the mutant is no different from the real code on the claim: my incircle program gives identical output on the real header and on the mutant (`p.out`, `pm.out`). So the real solver does not leave the centroid, which is what the finding assumes.
  - Read every yolk_2d call in the three files. All are symmetric configurations or assert only radius >= 0, an inequality, or a loose distance. No test fixes an expected value for an asymmetric input.
  - Worked out the expected value by hand: triangle (0,0),(4,0),(0,3), area 6, semiperimeter 6, incircle radius 1, centre (1,1). The real code returns r=1.3333, centre (1.3333,1.0000). For (0,0),(10,0),(1,1) it returns r=2.7487 with centre (3.6667,0.3333); the incircle there is small (about 0.49). The reported numbers match.
- **Independent check:** `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s04c_geometry_ii_tests/p.cpp`, compiled with `$CXX_HELPER --nomain`; the mutant build is `mut_test_*` with headers in `inc_mut/`. Decisive lines: `mut.out` "[  PASSED  ] 32 tests." twice and "[  PASSED  ] 16 tests."; `p.out` "n=3 r=1.3333 c=(1.3333,1.0000)".
- **Differences from the report:** none. The reviewer's stub returned the centroid directly; mine zeroes the step, which is the actual defect, and gives the same result.
- **Duplicates and related:** S02b-002 states the cause (solver never moves). S04c-001 is its test-side effect. Not searched further in other reports.
- **Note for the fix plan:** Add an incircle test (triangle 0,0 / 4,0 / 0,3 gives r=1, centre (1,1)) together with the solver fix.

### S04c-002 [P1] No test covers the even-n or supermajority line family (S02b-005)
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** tests/unit/test_yolk.cpp (whole file); tests/unit/test_geometry_integration.cpp (yolk_2d calls at 283, 300, 305, all odd n with default k).
- **How I tried to refute it:**
  - Grepped every yolk_2d and yolk_radius call in the three files. The only even-n call that checks a value is the collinear four-voter test (quantile_lines only, not yolk_2d). The only even-n yolk_2d test, `Asymmetric4Voters_NonNegativeRadius`, asserts radius >= 0. The only non-default k is k=3 with n=3 (unanimity, an inequality). So no n>3, k>simple-majority test exists.
  - Ran my own invariance check: 20 random configurations per n, radius of X against radius of the point-reflected X. n=5: max difference 0.0000. n=6: 0.0533. n=8: 0.0467 (`p.out`). A reflection cannot change the Yolk, so an invariance test would fail today for even n. My random draws differ from the reviewer's, so the sizes differ from their 0.1484 and 0.0618; the pattern (zero for odd, nonzero for even) matches.
  - Considered whether the claim needs a decision from the owner: the invariance test needs no decision, so the finding stands. Value tests for even n depend on Q22, which the report notes.
- **Independent check:** `work/s04c_geometry_ii_tests/p.cpp`, output `p.out` lines "n=5 maxdiff=0.0000", "n=6 maxdiff=0.0533", "n=8 maxdiff=0.0467". Test coverage by reading the grep results above.
- **Differences from the report:** the size of the even-n difference depends on the sample; mine is smaller (0.053 against 0.148). Qualitative claim unchanged.
- **Duplicates and related:** S02b-005 states the cause; S04c-002 is the missing test.
- **Note for the fix plan:** Add reflection, translation and permutation invariance tests for n = 4, 6, 8 and k > simple majority.
