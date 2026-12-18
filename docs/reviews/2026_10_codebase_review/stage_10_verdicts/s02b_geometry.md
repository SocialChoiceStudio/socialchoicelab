# Stage 10 check of stage_02b_geometry.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 6

All scripts and their saved output are in
`/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s02b_geometry/`.

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S02b-001 | P0 | FIXED | none | Fixed in 01f5aba: winset and IC with equal weights (2,2), (0.5,0.5), (3,3), (1.7,1.7), (4,4) now give the unit circle; no point inside the winset is unpreferred. |
| S02b-002 | P0 | CONFIRMED | P0 | yolk_2d returns the centroid (to 1e-8) for every case; triangle (0,0),(4,0),(0,3) gives r=1.333 at (1.333,1), true Yolk is the incircle r=1 at (1,1). |
| S02b-003 | P0 | FIXED | none | Fixed in 01f5aba: zero, negative and subnormal weights now throw an end-user error in C++, the C API and Python, for every metric; no crash. |
| S02b-004 | P1 | CONFIRMED | P1 | Clipping emits a duplicate vertex when a bisector hits a vertex; is_simple rejects the cell. A 2x2 grid of sites returns 3 of 4 cells empty, through the C API too. |
| S02b-005 | P1 | CONFIRMED | P1 | Only one edge of each median band is used; the result is not reflection-invariant (yolk_2d(-X) radius differs from yolk_2d(X)). Which edge rule is right is open (Q22). |
| S02b-006 | P1 | CONFIRMED | P1 | Default threshold 0.5 with ">=": weights {1,1}, one voter each side, gives TRUE both ways in Python and R; {0.3,0.1,0.2} and {3,1,2} disagree. |

### S02b-001 [P0] Equal non-unit salience weights make every preferred-to polygon the wrong size
- **Verdict:** FIXED
- **Severity after check:** none
- **Where it is now:** include/socialchoicelab/geometry/winset.h:110-122 (`pts_polygon` now calls `indiff::detail::level_set_at_distance_2d`); include/socialchoicelab/preference/indifference/level_set.h:197-223 (semi-axes `a0 = r / w[0]`, equal weights give `Circle2d{center, a0}` at :221). Moved from winset.h:131-132, which no longer builds its own circle.
- **How I tried to refute it:**
  - Read the code: there is now one shape builder shared by the winset and the IC; the equal-weight branch uses `a0 = r/w0`, not `r`.
  - Ran the finding's own input (one voter at (0,0), sq (1,0), k=1) with weights (2,2), (0.5,0.5), and (2,2.000001): area 3.1413 each (sampled circle of radius 1, 256 vertices; exact pi is 3.1416). `contains(0.9,0)` = 1 and `contains(1.05,0)` = 0 for all.
  - Two inputs of my own: weights (3,3) and (1.7,1.7) give the same correct result; a 3-voter case with weights (2,2) has 1,264 grid points inside the winset and 0 of them are not majority-preferred to sq.
  - The "also affects" IC part: `ic_polygon_2d` through sq (1,0) with weights (1,1), (2,2), (0.5,0.5), (4,4) has maximum radius 1.000000 every time.
  - Through the C API: `scs_winset_2d` with weights (2,2) gives contains(1.5,0) = 0 and contains(0.9,0) = 1. Through Python: the same.
- **Independent check:** `t001_003.cpp` (built with `$CXX_HELPER --capi --nomain`), output `t001_003.out`: lines `w=(2,2) area=3.1413 expect 3.1416 contains(0.9,0)=1 contains(1.05,0)=0`, `3-voter w=(2,2): inside=1264 inside-but-not-preferred=0`, `C API w=(2,2): contains(1.5,0)=0 contains(0.9,0)=1`. `t001b.cpp`, output `t001b.out`: `ic_polygon_2d w=(2,2) max radius=1.000000 (expect 1)`. `py003.py`, output `py003.out`: `[2, 2] ok contains(1.5,0)= False contains(0.9,0)= True`.
- **Differences from the report:** none at the time it was written; the line references are now stale because of the fix.
- **Duplicates and related:** S02a-001 is the same root cause in `level_set.h` (also fixed by 01f5aba; the fix made one builder for both). Test-coverage effects: S04b-002 area and the rows in S04f, S06b, S06c that list S02b-001 as untested.
- **Note for the fix plan:** none; keep a regression test with equal non-unit weights for every metric.

### S02b-002 [P0] `yolk_2d` never moves from the voter centroid
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** include/socialchoicelab/geometry/yolk.h:425-465 (start at centroid :425-432, step rule :458-460). Unchanged from the report; lines moved by about 5.
- **How I tried to refute it:**
  - Read the step rule: after the first iteration `best_r` equals `max_d` (or is below it), so `gap = max_d - best_r + 1e-10*spread` is about 1e-10*spread whenever the iterate does not get worse, and the step is `0.6*spread*gap/(iter+1)`, which is tiny. The iterate cannot leave the centroid in any useful way. The logic is unambiguous.
  - Known-answer case I worked out by hand: for 3 voters the median lines are the lines through one voter that separate the other two, so the Yolk is the incircle. Triangle (0,0),(4,0),(0,3) has incircle radius (3+4-5)/2 = 1 at (1,1). `yolk_2d` returns r = 1.333333 at (1.3333333202, 1.0), which is the centroid (4/3, 1).
  - Separate brute-force minimax in Python (my own code: 20,000 directions, pattern search) gives r = 0.99996 at (0.99996, 0.99996) for that triangle; for the report's 5-voter case it gives r = 2.593 at (5, 3.107), against yolk_2d's 3.180 at the centroid (5, 2.00000003); for a triangle (0,0),(6,0),(1,5) 1.651 against 1.961; for 11 random normal voters 0.2275 against 0.2457.
  - Checked whether the bug is masked: for the equilateral triangle the centroid is the Yolk centre and yolk_2d is right (0.288675), which is why existing tests pass.
  - Reachability: `scs_yolk_2d` (src/c_api/scs_api.cpp:2039-2067) calls it directly; `core_2d` uses its centre as its first candidate (include/socialchoicelab/geometry/core.h:162). Not bound in R or Python (Q14).
- **Independent check:** `t002.cpp` (`$CXX_HELPER --nomain`), output `t002.out`: `n=3 yolk centre=(1.3333333202,1.0000000000) r=1.333333 centroid=(1.3333333333,1.0000000000)`. `brute_yolk.py` and `run002.py`, output `run002.out`: `n=3 brute centre=(0.999955,0.999955) r=0.999955 f(centroid)=1.333333`; `n=5 brute centre=(5.000000,3.106675) r=2.593357`.
- **Differences from the report:** the report's line range is now :425-465. The size of the error depends on the input: 8% too large for my 11-voter random case, 33% for the right triangle; the report's "15% to 5x" is a range from its own cases, not a bound.
- **Duplicates and related:** this finding states the cause. Effects: S04c-001 and S04f-001 (tests cannot catch it), S06c row for `layer_yolk` (already decided by Q14). Related but separate cause: S03b-004 (NaN at large coordinates). Q14's Background already cites this finding as P0 and leaves the solver replacement to it, so it is not DECIDED.
- **Note for the fix plan:** replace the solver with an LP over the line set and add the (0,0),(4,0),(0,3) incircle test that Q14 requires; then recheck `core_2d`.

### S02b-003 [P0] Zero salience weight aborts the process in `winset_2d`
- **Verdict:** FIXED
- **Severity after check:** none
- **Where it is now:** include/socialchoicelab/preference/indifference/level_set.h:177-195 (`require_shape_weights_2d`), called from `winset_2d` (winset.h:210), `winset_2d_petal` (:281), `winset_with_veto_2d` (:394), `weighted_winset_2d` (:477) and `core_2d` (core.h:157); overflow guard at level_set.h:206-214. Moved from winset.h:116-119, :139-181.
- **How I tried to refute it:**
  - Finding's own inputs: weights (0,1) for Euclidean, Manhattan, Chebyshev and Minkowski p=3 now throw `std::invalid_argument` with an end-user message ("salience_weights[0] is 0 (weights entered: 0, 1) ... Use a small positive weight, or analyse the other dimension in 1D"). The process does not abort.
  - Inputs of my own: (1,0), (0,0), (-1,1) all throw for all four metrics. A subnormal weight 1e-310 (which makes r/w overflow to Inf) throws "the shape is too large to represent". The veto and petal variants with (0,1) throw.
  - C API: `scs_winset_2d(0.3, 0.5, ..., weights {0,1})` returns NULL with the same message in err_buf; exit code 0.
  - Python (with the quiet handler): `winset_2d` with `salience_weights=[0,1]` raises `SCSError` with the message; exit code 0.
- **Independent check:** `t001_003.cpp`, output `t001_003.out`: `w=(0,1) type=0 threw: winset_2d: salience_weights[0] is 0 ...`, `C API w={0,1}: handle=0x0 err=winset_2d: salience_weights[0] is 0 ...`. `t001b.cpp`, output `t001b.out`: `subnormal threw: winset_2d: the shape is too large to represent`, `veto threw`, `petal threw`. `py003.py`, output `py003.out`: `[0, 1] SCSError scs_winset_2d failed: ...`.
- **Differences from the report:** none at the time it was written. The fix follows Q18 (error, not clipping).
- **Duplicates and related:** Q18 records the decision. SCP (copilot_findings.md:17) names "the S02b-003 crash class" for other non-finite input. S06d's table row confirms the canvas now raises an error. Small side note, not a finding: with weight 1e-300 and sq on that axis, `r < 1e-12` makes the preferred-to set empty without an error; the true set is a very thin strip, so the result is close to right.
- **Note for the fix plan:** none; S06d notes Python raises `SCSInternalError` for the winset path, which Stage 6 tracks.

### S02b-004 [P1] Voronoi cells are dropped when a bisector passes through an existing vertex
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/geometry/voronoi_2d.h:89-117 (`clip_polygon_by_halfplane`; the duplicate comes from :104-110) and :187 (`cell.is_simple()` filter in `voronoi_cells_2d`). Unchanged from the report.
- **How I tried to refute it:**
  - Read the clipper: a vertex on the line counts as "in". When `v_prev` is on the line and `v_curr` is out, the intersection is `v_prev` itself and is pushed again. The mirror case (`v_prev` out, `v_curr` on the line) also pushes `v_curr` twice. So a duplicate appears every time a bisector passes exactly through a vertex.
  - Report's cases: sites (0,0),(1,1) in [-1,2]^2 give two empty cells (raw cell (-1,-1) (2,-1) (2,-1) (-1,2) (-1,2), not simple); sites (0,0),(2,0),(0,2) in [-1,3]^2 give only site 0's cell; nudging the box gives three correct cells with total area 18.9 = box area.
  - Input of my own: a 2x2 grid of sites (0,0),(2,0),(0,2),(2,2) in [-1,3]^2, where all bisectors meet at (1,1). Three of the four cells are empty; the returned area is 4 of 16. A generic input (0.1,0.2),(1.7,0.3),(0.4,1.9) is correct (total 16 of 16), so the failure is specific to exact hits, which integer or symmetric positions make common.
  - Reachability: through the C API `scs_voronoi_cells_2d_heap`, which the Python competition plot uses (python/src/socialchoicelab/plots.py:1137); called from Python it returns cell sizes [4, 0, 0, 0] for the grid. The R competition canvas uses the same entry (r/R/competition_canvas.R).
  - Severity: the cells feed only the competition overlay, not vote counts, so the effect is a missing region in a figure on ordinary input. P1 fits.
- **Independent check:** `t004.cpp` (`$CXX_HELPER --nomain`), output `t004.out`: `B 2x2 grid ... site 1 (2,0): 0 verts area=0.0000 | raw cell 5 verts simple=0 : (1,1) (1,1) (1,-1) (3,-1) (3,1)`, `total area 4.0000 of box 16.0000`. `py004.py`, output `py004.out`: `2x2 grid rc 0 cell sizes [4, 0, 0, 0]`.
- **Differences from the report:** none. The report names only the "previous on the line" branch; the "current on the line" branch also duplicates.
- **Duplicates and related:** this finding states the cause. Effects: S04b-003 (no Voronoi test can catch it) and S06d-005 (the fixture hides it). Related but separate: S02b-007 and Q7/Q24 (coincident sites).
- **Note for the fix plan:** drop consecutive equal vertices (or skip the intersection when an endpoint is on the line) and add the 2x2 grid case as a test.

### S02b-005 [P1] Yolk line family uses only one edge of each median band (even n, k-majority)
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/geometry/yolk.h:352-375 (`make_line` takes `projs[threshold - 1]`; directions only over [0, pi) at :365-368) and `quantile_lines_2d` at :92-142 (same single index, one orientation per voter pair). Unchanged from the report.
- **How I tried to refute it:**
  - Worked out the band by hand: in direction u, a line u.x = p has fewer than k voters strictly on each side exactly when p lies in [proj_(n-k+1), proj_(k)]. The code takes proj_(k) only. Direction u+pi would give the other edge, but directions are sampled only over [0, pi). For odd n with simple majority the two indices coincide, so only even n and k > floor(n/2)+1 are affected. The logic is unambiguous.
  - Test that does not depend on Q22: the Yolk of the mirrored voters -X must be the mirror of the Yolk of X under any definition. `yolk_2d` gives r = 0.865314 for X and 0.832245 for -X (8 random voters, simple majority), and 0.811663 against 0.807061 (7 voters, k = 5). One of my 8-voter cases happened to agree.
  - Independent brute force on both line families (my own code, same solver for both): for the three cases, the one-edge family gives r = 0.333, 0.522, 0.400, the full band gives 0.415, 0.737, 0.567, and the one-edge family on -X gives 0.229, 0.293, 0.331. The one-edge result depends on orientation.
  - Allowed? Q22 (even n and supermajority) is unanswered, so which definition the project follows is open. But both options in Q22 must give a mirror-equivariant result, and the current rule does not, so the defect stands either way.
  - Reach: C API `scs_yolk_2d` and the first candidate of `core_2d`; not bound in R or Python.
- **Independent check:** `t005.cpp` (`$CXX_HELPER --nomain`), output `t005.out`: `case 1 n=8 k=-1 yolk(X): r=0.865314 ... yolk(-X): r=0.832245`. `run005.py` (uses `brute_yolk.py`), output `run005.out`: `n=8 k=5 one-edge family r=0.521748 ...; full band r=0.736686 ...; one-edge on -X r=0.293200`.
- **Differences from the report:** none of substance. The report's numbers come from its own cases; mine differ in value but show the same effect. The correct definition for supermajority is open (Q22), so the suggested fix "add both band edges" is right for even-n simple majority (Koehler) and pending Q22 for k-majority.
- **Duplicates and related:** this finding states the cause. Effect: S04c-002 (no test covers it). Open question Q22 covers the definition.
- **Note for the fix plan:** depends on Q22; whichever option is chosen, add a test that yolk_2d(-X) mirrors yolk_2d(X).

### S02b-006 [P1] `weighted_majority_prefers` lets exactly half the weight win, in both directions
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/geometry/majority.h:228-243 (doc and default `threshold = 0.5`), :271-290 (double sums and the `>=` comparison after the loop). C API `scs_weighted_majority_prefers_2d` at src/c_api/scs_api.cpp:1300-1345; Python python/src/socialchoicelab/_functions.py:563; R r/R/functions.R:370.
- **How I tried to refute it:**
  - Read the rule: `x_weight >= threshold * total_weight` with default 0.5. With two equal halves both directions pass, so the relation is not asymmetric. The doc says it reduces to k = ceil(n/2), which confirms that exact half wins by design, against Q6's "more than half" default.
  - Allowed? Q6's "For reviewers" says to report "a default that lets exactly half the weight win". Q6's Implies list names the weighted winset defaults in C++, C API, Python and R, not this function, so this is an additional instance (Decision: Q6), not DECIDED work.
  - Python: two voters at (0,0) and (2,0), weights {1,1}: x=(0,0) over y=(2,0) is True, y over x is True, and unweighted `majority_prefers_2d` is False.
  - Rounding: the x side holds exactly half. Weights {0.3,0.1,0.2} give False, {3,1,2} give True, and {0.6,0.2,0.4} give False, so scaling the weights changes the answer.
  - R: the same results (TRUE both ways for {1,1}; FALSE for {0.3,0.1,0.2}, TRUE for {3,1,2}).
- **Independent check:** `py006.py`, output `py006.out`: `w={1,1} x=(0,0) over y=(2,0): True y over x: True unweighted majority x over y: False`, `w=[0.3, 0.1, 0.2] x side holds half: False`, `w=[3, 1, 2] x side holds half: True`. `r006.R`, output `r006.out`: `R w={1,1} x over y: TRUE y over x: TRUE`.
- **Differences from the report:** the report says "R if it is bound there"; it is bound in R (`weighted_majority_prefers_2d`, r/R/functions.R:370) and behaves the same. Line numbers have moved slightly.
- **Duplicates and related:** this finding states the cause (Decision: Q6). Effects: S04b-001 (a test asserts the half-weight behaviour) and the S06b probe `x_q6_wmaj_half`. S03a notes it is unchanged in the C API and did not re-report it. Separate cause in the same function's binding: S05c-001 (weights length not checked).
- **Note for the fix plan:** apply Q6's rule (default "more than half" via a sentinel, explicit threshold "at least", exact sums) in C++, C API, R and Python together, and rewrite the S04b-001 test.
