# Stage 10 check of stage_08_app_website.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 6

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S08-001 | P1 | CONFIRMED | P1 | Dockerfile copies no tests/; CMake generate stops on the 36 missing test sources |
| S08-002 | P1 | CONFIRMED | P1 | 422 detail is a list; new Error(list).message is "[object Object]" |
| S08-003 | P1 | CONFIRMED | P1 | 0.56 x 25 voters gives k=15, exact answer is 14; winset differs |
| S08-004 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Cost and blocking are real; P1 only if Q49 (unanswered) is b or c |
| S08-005 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | No size, name or concurrency limit is real; P1 only if Q49 is b or c |
| S08-006 | P1 | DECIDED | P2 | Label is covered by Q5 (exact is_empty); the 4e-15 sliver in the figure is new and minor |

### S08-001 [P1] app/Dockerfile cannot build
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** app/Dockerfile:19-26 (COPY CMakeLists.txt, include/, src/; cmake -B build). CMakeLists.txt:81 onward, 38 add_executable lines, test sources under tests/unit/. No .dockerignore, no option or if(EXISTS) around the tests.
- **How I tried to refute it:**
  - Looked for a guard (option, if(EXISTS)) around the test targets: none; add_executable runs unconditionally after enable_testing().
  - Looked for a way the Dockerfile supplies tests/: it copies only three paths.
  - Checked that --target scs_api might avoid the problem: the error is raised at the generate step of cmake -B build, before any target is built.
- **Independent check:** work/s08_app_website/mini/ (a project with an add_executable whose source is missing). `cmake -B build` prints "Cannot find source file: tests/unit/t.cpp" and "CMake Generate step failed." The real configure was not run (needs network for FetchContent and CGAL, no Docker).
- **Differences from the report:** none.
- **Duplicates and related:** stage_01 K11 (Dockerfile not build-verified) states the unverified fact; S08-001 states the cause.
- **Note for the fix plan:** copy tests/ or add an option that leaves test targets out, then build the image once.

### S08-002 [P1] "[object Object]" for every validation error
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** backend/app/static/app.js:107-109 (throw new Error(payload.detail || ...)).
- **How I tried to refute it:**
  - Looked for a custom exception handler in main.py: none, so FastAPI's default 422 with a list is returned.
  - Posted n_voters 6000 with TestClient: 422, detail is a list of objects.
  - Checked the page's own guard: index.html has min only, no max, so 6000 reaches the server.
- **Independent check:** work/s08_app_website/t2.py gives 422 with a list detail. `node -e 'new Error([{a:1}]).message'` prints "[object Object]"; two items print "[object Object],[object Object]".
- **Differences from the report:** none.
- **Duplicates and related:** none found.
- **Note for the fix plan:** join loc and msg of each item; add max attributes to the inputs.

### S08-003 [P1] Supermajority fraction rounding
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/service.py:174 (k = math.ceil(fraction * n_voters)); report said 178.
- **How I tried to refute it:**
  - Computed the expected k with exact fractions (Fraction("0.56") x 25 = 14); the float product is 14.000000000000002, ceil gives 15.
  - Ran the service end to end with 25 random voters at 0.56: summary reports k=15.
  - Compared winsets: k=14 bbox x 44.82 to 51.10; k=15 bbox x 46.97 to 50.56. The drawn winset is the k=15 one.
  - Counted wrong pairs for 2 to 200 voters and slider values 0.51 to 1.00: 13 of 9,950, all with 25 or more voters. Reach is narrow (manual entry of 25 or more voters).
- **Independent check:** work/s08_app_website/t3.py, t3b.py. Output: "{'kind': 'supermajority', 'fraction': 0.56, 'k': 15}" and "13 9950".
- **Differences from the report:** line is 174 not 178. Count matches the review session's 13 pairs.
- **Duplicates and related:** S08-021 and Q51 (meaning of the fraction; Q51 already says the arithmetic error is fixed whatever the answer). The library's own winset.h:524 uses a similar ceil(threshold * n); not checked here.
- **Note for the fix plan:** use Fraction(str(f)) or round the product before ceil; add a 0.56 with 25 test.

### S08-004 [P1] Shiny app has no voter limit
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2 (P1 if Q49 is answered b or c)
- **Where it is now:** app/app.py:122-155 (no cap), app/app.py:158-166 (synchronous reactive.calc), service.py:268 onward.
- **How I tried to refute it:**
  - Timed the service myself: 20 voters 0.22 s, 40 voters 1.61 s, 70 voters 8.28 s. Matches the report.
  - Read shiny/_utils.py: a sync function is wrapped in an async def that calls it directly, so it runs on the event loop and blocks other sessions. I did not start a server; the two-visitor timing is by reading plus the reviewer's run.
  - Checked who can reach the app: owner_questions Q49 (unanswered) and Q9 text call the current use local single-user. The Dockerfile and design note aim at a host, but nothing is deployed.
- **Independent check:** work/s08_app_website/t4.py ("20 0.22 / 40 1.61 / 70 8.28").
- **Differences from the report:** none on the facts. Severity is open pending Q49.
- **Duplicates and related:** S08-005 (same Q49 dependence); Q50 asks for the limits.
- **Note for the fix plan:** answer Q49 and Q50 first; then cap manual voters and move the call off the event loop.

### S08-005 [P1] Website has no limit on size, name length or concurrent runs
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2 (P1 if Q49 is answered b or c)
- **Where it is now:** backend/app/models.py:75 (name: str), backend/app/main.py:65-77 (plain def endpoint), app.docs_url "/docs" and openapi_url "/openapi.json" are on.
- **How I tried to refute it:**
  - Posted 12 competitors with 2,000,000-character names (24 MB body): 200 with a 48 MB response. No size or name limit.
  - Ran the largest request the model allows (5,000 voters, 12 competitors, 500 rounds, 100 seats with the hare rule): 1.12 s, 0.69 MB, 355 MB peak. Eight at once: all 200, 3.0 s, 2.36 GB peak. I did not run 30 at once.
  - Checked the intended use: Q9 text says this is fine for local single-user use; hosting is Q49, unanswered.
- **Independent check:** work/s08_app_website/t5.py, t5b.py. Output: "longname 200 24000838 48019620" and "eight ... 8 3.0 2.356 GB peak".
- **Differences from the report:** the report's 6 names of 5 MB (30 MB request) was not repeated; my 12 x 2 MB shows the same thing. The 30-at-once figures (6.1 GB) were not repeated.
- **Duplicates and related:** S08-004, Q9 note, Q49, Q50, stage_01 K11.
- **Note for the fix plan:** body and name limits, a concurrency cap, a time limit, docs off for hosting; numbers from Q50.

### S08-006 [P1] "Winset empty: False" for a status quo nobody can beat
- **Verdict:** DECIDED
- **Severity after check:** P2
- **Where it is now:** service.py:285-286 and the summary at about line 304 (winset.is_empty()); app/app.py:201-202. Python Winset.is_empty calls scs_winset_is_empty.
- **How I tried to refute it:**
  - Ran six cases through the service. Diagonal voters (0,0),(1,1),(2,2) sq (1,1): False; two voters on the diagonal: False; five collinear on the diagonal: False; anti-diagonal: False; voters on the x axis and on the y axis: True. So the report's result holds and depends on the line direction.
  - For the first case the canvas holds one winset path whose points are within 2.2e-15 of (1,1), and the bbox is 1 +/- 2.2e-15.
  - The truth is empty (middle voter on a line is the Condorcet winner), so False is wrong.
  - Q5 decides that is_empty on winset_2d handles must be exact and lists scs_winset_is_empty (scs_api.cpp:1491). service.py calls that function, so the label is repaired by the Q5 work with no service.py change.
- **Independent check:** work/s08_app_website/t6.py, t6b.py. Output: "diag3 False", "diag2 False", "x3 True", "y3 True", "diag5 False", "anti3 False"; sliver path xy about 1 +/- 2e-15.
- **Differences from the report:** what is new is small: the sliver drawn in the figure (invisible) and the point that Q5's background sentence ("non-empty from polygons is always reliable") fails when two preferred-to regions only touch. The wrong label itself is decided work.
- **Duplicates and related:** Q5; S03a-015 and S04b findings on winset emptiness; S04c polygon-emptiness tests.
- **Note for the fix plan:** do the Q5 exact test; then drop zero-area winset polygons in layer_winset or the service; amend the Q5 background text.
