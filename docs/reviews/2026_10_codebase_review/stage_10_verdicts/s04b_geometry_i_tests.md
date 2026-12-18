# Stage 10 check of stage_04b_geometry_i_tests.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 4

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S04b-001 | P1 | PARTLY | P3 | Test does assert both directions true, but it passes an explicit threshold 0.5, which Q6 defines as "at least"; the Q6 fix would not break it |
| S04b-002 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No near-quota weighted test exists; the bug is real; missing tests are decided work under Q6 "Implies" |
| S04b-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Voronoi tests use no vertex-hitting bisector; bug reproduced (cells with 0 vertices); test gap is P2 |
| S04b-004 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No near-Plott test exists; bug reproduced; tests are listed under Q5 "Implies" |

Severity reason (all four): the rubric rates an untested branch P2. The underlying bugs (S02b-004, Q5, Q6) are already tracked and rated P1 in their own findings. Rule 1 of the owner decisions says work listed under "Implies" (including the Q5 and Q6 test lists) is not a new finding.

### S04b-001 [P1] A test asserts that exactly half the weight wins in both directions
- **Verdict:** PARTLY
- **Severity after check:** P3
- **Where it is now:** tests/unit/test_copeland.cpp:171-184 (not moved). Code under test: include/socialchoicelab/geometry/majority.h:255 (default `threshold = 0.5`), :292 (`x_weight >= threshold * total_weight`).
- **How I tried to refute it:**
  - Read the test. It calls `weighted_majority_prefers(..., kEuc, 0.5)` with an explicit 0.5 and asserts true in both directions. Both facts in the report are right.
  - Compared with Q6. Q6 says an explicit threshold means "at least threshold x total weight". So with an explicit 0.5, both directions true is the decided behaviour. The finding says the Q6 fix makes this test fail. It would not, because the test never uses the default.
  - Ran the default call: wmp(x,y)=1, wmp(y,x)=1, `majority_prefers`=0. So the default-threshold bug (S02b-006) is real, but this test does not exercise the default.
- **Independent check:** `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s04b_geometry_i_tests/t.cpp`, run as `$W/t`. Output: `001 default thr: wmp(x,y)=1 wmp(y,x)=1 majority_prefers(x,y)=0`.
- **Differences from the report:** the test does not "assert S02b-006 as a requirement" and the Q6 fix does not make it fail. Its comment ("Tie is resolved in favour of x") is misleading for a default call, but valid for an explicit threshold. What is true: no test covers the default threshold at an exact half.
- **Duplicates and related:** S02b-006 (the bug).
- **Note for the fix plan:** keep this test as the explicit "at least" case; add a default-threshold exact-half test expecting false in both directions.

### S04b-002 [P1] No test can catch the weighted-winset errors that Q6 decided against
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_winset_ops.cpp:209-278 (read).
- **How I tried to refute it:**
  - Searched the tests for a near-quota case: grep for "2.004" in tests finds nothing outside an unrelated hit. The only weights used are {1,1,1}, {2,1,1}, with threshold 0.5 or 1.0.
  - Read `DoubleWeightVoterChangesOutcome`. The assertion on `ws_equal` is conditional, and the symmetric-difference check passes for any change. Both points are right.
  - Reproduced the report's case. Voters (0,0), (2,0), (1,2), status quo (1,0.5), point (1.0,0.2) preferred only by voters 0 and 1.
- **Independent check:** same program. Output: `002 w3=2.004 contains=1` and `002 w3=2 contains=1`. With weight 2.004 the two weight-1 voters hold 2.0 of 4.004, a losing coalition, yet the point is in the winset.
- **Differences from the report:** none in the facts. The severity is lower because the missing tests are listed in Q6 "Implies".
- **Duplicates and related:** Q6 decided work; S02b-006 and the weighted winset finding in Stage 2.
- **Note for the fix plan:** add the Q6 tests with the Q6 rewrite, not before.

### S04b-003 [P1] No Voronoi test could catch S02b-004 (cells dropped when a bisector hits a vertex)
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_voronoi_2d.cpp:15-55 (read; only `TwoSitesBbox`, `ThreeSites`, `InvalidNSites`).
- **How I tried to refute it:**
  - Read the tests. The first uses sites (0,0), (2,0), the second an equilateral triangle. Neither has a bisector through an existing vertex. Neither checks that cell areas sum to the box area. Right.
  - Ran the report's inputs against today's code.
- **Independent check:** same program. Output: sites (0,0),(2,0),(0,2) in [-1,3]^2 give cells with 4, 0, 0 vertices and area sum 4 of 16. Sites (0,0),(1,1) in [-1,2]^2 give 0 and 0 vertices, area sum 0 of 9. The bug is live and the tests would not catch it.
- **Differences from the report:** none in the facts.
- **Duplicates and related:** S02b-004 and Q7 (the bug and its fix tests).
- **Note for the fix plan:** the partition-area helper belongs in the Q7 / S02b-004 fix.

### S04b-004 [P1] No test has a core that sampled polygons would miss (Q5 near-Plott cases)
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** tests/unit/test_core.cpp:116-147; tests/unit/test_winset.cpp (WinsetEmpty group). The only "Plott" hits in tests are a comment in test_winset.cpp:36 and an unrelated C API hull test.
- **How I tried to refute it:**
  - Searched for near-Plott cases (rotated voter, 0.03, 0.01, 0.003): none in the slice.
  - Reproduced the report's five-voter case with one voter rotated by delta, 64 samples.
  - I did not independently prove the true winset is non-empty; I rely on the owner's Q5 text, which gives the same measurement.
- **Independent check:** same program. Output: `004 d=0.03 winset_empty=1 core=found`, same for 0.01 and 0.003. `d=0` also gives empty and core found, which is correct for exact symmetry.
- **Differences from the report:** none in the facts.
- **Duplicates and related:** Q5 decided work (its "Implies" lists these exact tests).
- **Note for the fix plan:** add the three delta cases and the exact-symmetry case with the Q5 exact test.
