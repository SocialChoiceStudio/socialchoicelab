# Stage 08: Shiny app, service layer and website
Model / effort: Sonnet 5.5, high.   Commits: `socialchoicelab` 10e7286, `socialchoicestudiowebsite` 03d9c52.
Files reviewed: 22 files, about 2,180 lines, every line read (library side 835 lines, website side 1,344 lines). Scratch scripts and outputs are in `/private/tmp/claude-501/s/655019594056/scratchpad/stage8/work/` (called `$S8/work/` below).
Not read: Stage 1 map section 4.6 does not exist (the file has 4.1 to 4.5; only the competition and plotting flows were read); Q16 to Q48 in the owner questions were not read (Q1 to Q15 were read in full). `plots.py`, `_competition.py` and the C++ headers were read only where a call led there.
Coordinator note (review session, 2026-12-18): the Stage 1 map does have a section 4.6 ("Website / hosted app request", `stage_01_architecture_map.md:160-162`); the reviewer missed it. Its three points (no size limits seen, only `ValueError` becomes a 400, the app calls the service layer and shows the result in an iframe) are each covered by this report (S08-005, S08-008, the Contracts section), so nothing is lost. Of the questions not read, three are answered: Q16 and Q17 are about documents (Stage 9), and Q18 is about a weight of 0, which this stage's code never sets. None of them changes a finding here. All six P1 findings were re-checked by the review session with its own scripts in `/private/tmp/claude-501/s/655019594056/scratchpad/stage8/recheck/`; none was false. Each has a note below.

## Summary

- **No P0.** Six P1, fourteen P2, eight P3 (28 findings). Every P1 is confirmed by a script.
- **The most important point.** Nothing the user sees in the Shiny app or in the website's text panels is a number the library did not compute: all nine round-by-round fields of `/api/competition/run` equal a direct library run bit for bit (table "Response against the library"). The wrong numbers come from the layer between: the service layer turns a supermajority fraction into a voter count with floating-point arithmetic (S08-003: 56% of 25 voters becomes 15 voters, not 14), and the summary line reports "Winset empty: False" for a status quo that no coalition can beat (S08-006, Q5).
- **Errors.** Every failure the library reports as `SCSError` (S05c-010) misses the `except ValueError` in the Shiny app and in the website. In the app, the user sees raw library text in three output boxes (S08-007). In the website, the user sees "Competition run failed due to an unexpected server error." and the cause is not logged anywhere (S08-008). Every ordinary validation mistake on the website page (voters above 5,000, rounds above 500, an empty box) shows the text "[object Object]" (S08-002).
- **Limits.** Neither front end limits its input. The app computes a winset for any number of typed voters: 70 voters take 8.5 s, 100 voters take 23 s, 1,000 voters did not finish in 60 s, and one visitor's computation blocks every other visitor (S08-004). The website accepts 30 simultaneous maximum-size requests (6.1 GB peak memory, 29 s) and a 30 MB request body (S08-005).
- **Q15.** The website repeats, hard-codes or decides more than the Implies list covers (S08-014 to S08-017): the stream-name list, the option lists and defaults, the voter drawing, the heading normalisation, and a second copy of the `HTMLWidgets` stand-in that the page calls through underscore names. The Shiny app follows the model well: it calls only public names and holds no payload code.
- **Dockerfile.** It cannot build as written: it copies only `CMakeLists.txt`, `include/` and `src/`, but `CMakeLists.txt` names 36 test source files under `tests/` (S08-001). Docker is not installed, so this was shown by checking the build context and by reproducing CMake's behaviour on a small project.
- **Tests.** Nothing runs the website tests or `app/tests` automatically. With the library missing, the website tests pass with two skips. The website test that serves `competition_canvas.js` passes while the page is broken (S08-018, S08-019).

## Contracts this layer provides

For later stages and for the Q15 work.

**Service layer (`run_spatial_voting_mvp`)**
- Request and result are plain data. Checked: for the three usable scenarios and for manual voters, with all eight overlay combinations, `json.dumps(result, allow_nan=False)` succeeds, the request dict is not changed, two calls with the same request give identical results, and an earlier call with other inputs does not change a later result (`$S8/work/s05_plain_cost.py`).
- Rejected with `ValueError` and a message that says what failed and what was given: wrong types, a missing status quo, fewer than 2 voters, `fraction` outside (0.5, 1.0], an unknown overlay key, an unknown scenario, an unknown theme (the theme message names an internal function, `scl_theme_colors`).
- Passed through unchecked, so a library `SCSError` (not a `ValueError`) comes out: `NaN`, infinity, and values so large that a shape overflows (S08-007).
- Silently ignored: any top-level key that is not read (a misspelled `decison_rule`), `fraction` given with `majority`, `manual_status_quo` given with a scenario (S08-012). A string such as `"False"` for an overlay counts as true.
- `k`: `majority` reports `floor(n/2) + 1` and passes -1 to the library. Checked for n = 2 to 10 that -1 and `floor(n/2) + 1` give the same winset (`$S8/work/s10_majority_k.py`). `supermajority` uses `ceil(fraction * n)` in floating point (S08-003).
- Cost grows as roughly n to the power 4.5 in the number of voters (library `winset_2d`); nothing limits n (S08-004).
- Names a user can type never reach the figure: manual voters are named `V1`, `V2`, ... and the title is the scenario name or "Manual entry". So the unescaped-text findings S07a-004 and S07b-002 have **no reach** through the app or the service layer today.

**Shiny app**
- Calls only public names (`socialchoicelab.list_scenarios`, `load_scenario`, `run_spatial_voting_mvp`, and `socialchoicelab.plots.render_spatial_voting_html`, which is in `plots.__all__`).
- One reactive calculation (`result_or_error`) feeds the banner, the figure, the summary and the download, so they always agree. Any change to any input reruns the whole service call, including the winset.
- Typed text shown in the error banner is escaped (checked with `<img src=x onerror=alert(1)>` and `</script><script>alert(1)</script>`; the page text contains `&lt;`).

**Website**
- `/api/competition/run` returns library results unchanged (table below). The `canvas_payload` equals the library's `animate_competition_canvas` payload except the differences in Q15 "Background" (names without strategy label, trail length, no `overlays_static`).
- Text from the form reaches the page only through `textContent` (`app.js:67-74`) and through the canvas JSON. No HTML string is built, so S07a-004 has no reach through the website. Checked in `node` with a name of `<img src=x onerror=alert(1)>`.
- Library `SCSError` and Python `OverflowError` become HTTP 500 with a fixed text and no log line. Only `ValueError` becomes 400 (S08-008).
- Every run builds its own `StreamManager` objects; no state is shared between requests.

## Findings

### S08-001 [P1, confirmed] `app/Dockerfile` cannot build: the build context lacks the test sources that `CMakeLists.txt` names
- **Where:** library: `app/Dockerfile:19-24` (`COPY CMakeLists.txt`, `COPY include/`, `COPY src/`, then `cmake -B build`); `CMakeLists.txt:81` onward (36 `add_executable` calls with sources under `tests/unit/`, not behind any option or `if(EXISTS ...)`). Stage 1 K11.
- **What:** The first build stage copies three paths. `CMakeLists.txt` defines 36 test programs from `tests/unit/*.cpp` (plus `test_c_api` and two guarded `scratch/` programs). `tests/` is not copied. CMake checks every source of every target when it generates build files, so `cmake -B build` stops before `--target scs_api` is reached.
- **Failure scenario:** `docker build -f app/Dockerfile -t socialchoicelab-mvp .` fails in the first stage with "Cannot find source file: tests/unit/test_distance_functions.cpp" and "CMake Generate step failed". The container deployment that `hosted_mvp_design.md` and `app/README.md` describe does not exist.
- **Evidence:** `$S8/work/s11_docker_sources.py` against a folder holding only the three copied paths: 49 source files named, 11 present, 38 missing, 36 of them not guarded by `if(EXISTS`. `$S8/work/cmake_mini/` shows CMake 4.2.3 stops with "Cannot find source file" and "Generate step failed" for the same situation. The real configure was not run: it needs the network (`FetchContent` of googletest and Eigen) and CGAL, and Docker is not installed.
- **Suggested fix:** Copy `tests/` too (the configure step needs it), or add a CMake option that leaves the test targets out and set it in the Dockerfile. Then build the image once; nothing has ever verified this file.
- **Also affects:** `app/README.md:25-32`, `docs/architecture/hosted_mvp_design.md` ("What exists" describes a Dockerfile that builds the library).
- **Coordinator note (review session, 2026-12-18):** confirmed with the real build file. `cmake -B build -DCMAKE_BUILD_TYPE=Release` (the Dockerfile's own command, line 25) was run on a folder holding only `CMakeLists.txt`, `include/` and `src/` at `10e7286`, with googletest and Eigen supplied from local copies so that no network was needed: exit code 1, 36 "Cannot find source file" errors, "CMake Generate step failed", no build files written. The same folder with `tests/` added configures (exit code 0). Run with CMake 4.2.3 on macOS, not in Docker (`recheck/docker_configure.log`, `docker_configure_with_tests.log`).

### S08-002 [P1, confirmed] Website page shows "[object Object]" for every validation error
- **Where:** website: `backend/app/static/app.js:107-109`; `backend/app/models.py:34, 63, 67, 87` (the limits); `index.html:52, 56` (no `max`).
- **What:** FastAPI answers a validation failure with HTTP 422 and a body whose `detail` is a list of objects. `app.js` does `throw new Error(payload.detail || "Simulation failed.")`. An `Error` built from an array of objects has the message `[object Object]`.
- **Failure scenario:** A visitor types 6000 in "Voters" (the box has `min="1"` and no `max`; the server limit is 5,000), or 501 in "Max rounds" (limit 500), or sets X min equal to X max, or empties a number box (an empty box becomes 0 through `Number("")`, so `n_voters` 0 or `max_rounds` 0 is sent). The status line turns red and reads `[object Object]`. With two errors it reads `[object Object],[object Object]`. The server's own message ("Input should be less than or equal to 5000", location `voter_generation.n_voters`) is thrown away. This meets none of the three parts of the end-user rule.
- **Evidence:** `$S8/work/appjs_harness.js` runs the real `app.js` in `node` with stand-ins and the 422 body shape that FastAPI sent in `$S8/work/web_cases1.sh` (the 422 for `seed: 1.5`); status text is `"[object Object]"`. Emptied boxes: request body sent has `"n_voters":0,"max_rounds":0`, status `[object Object]`.
- **Suggested fix:** When `detail` is a list, join each item's `loc` (without `body`) and `msg`; also put the limits in the `<input>` attributes so the browser stops the request first.
- **Also affects:** none.
- **Coordinator note (review session, 2026-12-18):** confirmed. A request with 6,000 voters returns 422 with `detail` as a list holding one object; `new Error(detail).message` in `node` is `[object Object]` (`recheck/rc_002_005.py`).

### S08-003 [P1, confirmed] A supermajority fraction is turned into a voter count with floating-point rounding, so the winset is computed for one voter too many
- **Where:** library: `python/src/socialchoicelab/service.py:178` (`k = math.ceil(fraction * n_voters)`).
- **What:** The meaning of fraction `f` is "at least `f` of the voters", that is the smallest `k` with `k / n >= f`. The code multiplies in binary floating point and rounds up. When `f * n` is mathematically a whole number but the binary product lands a hair above it, `ceil` goes up by one.
- **Failure scenario:** 25 manual voters, slider at 0.56 (the slider has step 0.01): `0.56 * 25` is `14.000000000000002`, so `k = 15` instead of 14. The summary line shows "(k=15)", and the drawn winset is the one for 15 voters. For one test set of 25 voters the winset for k = 14 has bounding box x 48.30 to 53.13, y 48.69 to 51.57; the one the service drew (k = 15) has x 49.56 to 51.54, y 49.11 to 51.11. Searching all slider values 0.51 to 1.00 (step 0.01) with 2 to 5,000 voters: 372 of 249,950 pairs are wrong, all with 25 or more voters (for example 0.55 with 100, 0.54 with 450); every wrong pair is one voter too many. The bundled scenarios have at most 11 voters, so only manual entry reaches this.
- **Evidence:** `$S8/work/s02_fraction_search.py`, `$S8/work/s22_k_effect.py`.
- **Suggested fix:** Compute `k` with exact arithmetic on the decimal the user gave, for example `fractions.Fraction(str(fraction))` or `decimal.Decimal`, or round the product to 9 digits before `ceil`. The result also needs a test with a product that is not exact (0.56 with 25).
- **Also affects:** none (R has no service layer, by decision).
- **Coordinator note (review session, 2026-12-18):** confirmed. `0.56 * 25` is `14.000000000000002` and the service reports `k = 15` for 25 voters at 0.56; the winset for 15 differs from the one for 14. For 2 to 200 voters and the slider's values, 13 pairs give one voter too many, the smallest being 0.56 with 25 (`recheck/rc_003_006.py`).

### S08-004 [P1, confirmed] The Shiny app has no limit on voters; cost grows steeply and one visitor blocks all others
- **Where:** library: `app/app.py:122-155` (no cap on typed lines), `app/app.py:158-166` (a synchronous calculation), `python/src/socialchoicelab/service.py:268-296` (no cap). Stage 1 K11.
- **What:** `winset_2d` takes time that grows about as n^4.5 (library, Stage 2). The app passes every typed voter straight through. Shiny for Python runs a synchronous render or calculation function directly inside the server's event loop (`shiny/_utils.py:298-299`, `fn_async` just calls `fn`), so while one session computes, no other session is served. Any input change (even ticking an overlay box) reruns the winset, because the service call is one unit.
- **Failure scenario:** One visitor pastes 70 random voters and the page does not answer for 8.5 s; with 100 voters, 23 s; with 1,000 voters the call had not finished after 60 s (stopped by my limit). During the 8.5 s a second visitor who opens the default scenario waits 7.5 s for a result that takes 0.03 s alone. On a hosted app with the Dockerfile's single process, one request is enough to take the app away from everyone. If the app is only ever run on one person's computer, the cost is their own wait (P2).
- **Evidence:** `$S8/work/s06_winset_cost.py` (service time: n=20 0.20 s, n=40 1.48 s, n=60 5.05 s, n=80 11.64 s, n=100 23.2 s). `$S8/work/shiny_block.py` against the app started on 127.0.0.1:8770 (stopped by process id afterwards): "B alone 0.03 s; A (70 manual voters) 8.49 s; B while A is running 7.50 s". Machine: 12 cores, load average 2 to 3. The time is the same for majority and for supermajority (n=50: 2.93 s for k = 26, 30, 38 and 50).
- **Suggested fix:** Decide a voter limit for manual entry (and state it in the page and in `run_spatial_voting_mvp`), and run the computation off the event loop (a Shiny extended task, or a process pool). The limit must be chosen by the owner (see Open questions).
- **Also affects:** `hosted_mvp_design.md` "Not yet done" (already says limits are missing; this gives the numbers).
- **Coordinator note (review session, 2026-12-18):** confirmed. Service time with random voters: 20 voters 0.22 s, 40 voters 1.57 s, 70 voters 7.95 s. The two-visitor script was run again against a fresh copy of the app on 127.0.0.1:8770 (stopped afterwards): the default scenario alone answered in 0.03 s, and in 7.10 s while another session computed 70 voters (8.09 s). The severity depends on Open question 1 (`recheck/rc_004.py`).

### S08-005 [P1, confirmed] The website has no limit on request size, name length or simultaneous runs
- **Where:** website: `backend/app/models.py:75` (`name: str`, no length), `backend/app/main.py:65-77` (plain `def` endpoint, no limit, no timeout); no body-size limit anywhere. Q9 "Implies", Stage 1 K11.
- **What:** The model limits voters (5,000), competitors (12), rounds (500) and seats (100), but not the size of the body, the length of a name, or how many runs go at once. FastAPI runs the plain `def` endpoint in a thread pool (40 threads by default), and each maximum run holds about 300 MB.
- **Failure scenario:** (a) 30 simultaneous requests of 5,000 voters, 12 competitors, 500 rounds, 100 seats took 28.8 s and a peak of 6.1 GB (8 simultaneous: 2.5 s, 2.4 GB). With the default 40 threads, a few dozen requests from one stranger take the host's memory. (b) A 30 MB request (six competitor names of 5,000,000 characters) was accepted and answered with a 60 MB response, because names are echoed twice (`competitor_names` and `canvas_payload`). (c) `/docs`, `/redoc` and `/openapi.json` are served. If only the owner runs it on their own computer (the README and the title say "Local GUI"), this is P3; Q15 calls the website a live project, so for a reachable page it is P1.
- **Evidence:** a single maximum request: 1.14 s, 1.0 MB response, 357 MB peak. `$S8/work/web_big.py`, `$S8/work/web_concurrent.py`, `$S8/work/web_bigname.py`, all with FastAPI's `TestClient`, no network, machine load average 2 to 3, 12 cores.
- **Suggested fix:** Put a body-size limit and a name length (for example 100) in the model, limit concurrent runs (a semaphore or a small process pool, as Q9 "Implies" suggests), set a time limit, and switch off the interactive docs for a public deployment.
- **Also affects:** none.
- **Coordinator note (review session, 2026-12-18):** confirmed. Largest request the model allows: 1.17 s, 0.93 MB response. A name of 2,000,000 characters is accepted and comes back in a 4 MB response. Eight largest requests at once: all 200, 2.55 s, 2.39 GB peak. The 30-at-once and 30 MB runs were not repeated. The severity depends on Open question 1 (`recheck/rc_002_005.py`).

### S08-006 [P1, confirmed] "Winset empty: False" is shown, and a sliver is drawn, for a status quo that nobody can beat
- **Where:** library: `python/src/socialchoicelab/service.py:286-288, 304` (`winset.is_empty()`); `app/app.py:201-202`. Decision: Q5.
- **What:** The service takes the emptiness of the sampled polygons as the answer. When two preferred-to regions only touch (circles tangent at the status quo), floating-point error leaves a polygon with three vertices about 4e-15 across, and `is_empty()` reports False.
- **Failure scenario:** Voters (0,0), (1,1), (2,2) with the status quo (1,1), the middle voter, who is the Condorcet winner (voters on a line). The summary line reads "Winset empty: False" and the figure shows a winset drawn as one 3-vertex path at (1,1) with bounding box 1 ± 2.2e-15. The same happens for two voters (0,0), (2,2) with the status quo (1,1), and for five collinear voters with the status quo at the middle one. Voters on the x axis give the correct True, so the result depends on the direction of the line. Q5 says a Condorcet or core decision must not rest on polygon emptiness. The new exact function in Q5 "Implies" lists the C++ core, the C API, `core.h` and the bindings, but not `service.py` or the app summary.
- **Evidence:** `$S8/work/s08_tangent.py`.
- **Suggested fix:** When the exact test exists (Q5), have the service call it for `winset_is_empty` and drop a winset whose area is zero from the figure. Label the line "Winset empty (exact)" or similar only once that is true.
- **Also affects:** Q5 "Implies" list (add `service.py:304` and the app summary line).
- **Coordinator note (review session, 2026-12-18):** confirmed. Voters (0,0), (1,1), (2,2) with the status quo at (1,1): `winset_is_empty` is False and the figure holds one path about 4e-15 across; the same voters on the x axis give True. Two things for Stage 11. (1) The repair is already decided: Q5 "Implies" makes `scs_winset_is_empty` exact for `winset_2d` handles, and `service.py:287` calls that function, so the summary line is corrected by the Q5 work with no change to `service.py`. What still needs its own step is the sliver in the figure. (2) This case is new for Q5 itself. Q5 "Background" says that "non-empty" from the polygons is always reliable; here the true winset is empty and the polygons say non-empty, so that sentence does not hold when two preferred-to regions touch at the status quo. No earlier stage reported it (`recheck/rc_003_006.py`).

### S08-007 [P2, confirmed] The Shiny app does not catch library errors: typed `nan`, `inf` or `1e999` give three raw error boxes and an empty download
- **Where:** library: `app/app.py:134, 149, 165` (`float()` accepts `nan`, `inf`, `1e999`, `1_000` and other Python number spellings; `except ValueError` only); `python/src/socialchoicelab/service.py:63-67, 130-134` (no finite check). Related: S05c-010.
- **What:** `float("nan")` and `float("inf")` succeed in Python, `_flat_pairs` accepts any `float`, and the library then rejects the value with `SCSError`, which is not a `ValueError`. The `except ValueError` at `app.py:165` does not catch it, so each of the three outputs that read the calculation (`error_banner`, `canvas`, `summary_text`) raises.
- **Failure scenario:** The user types `nan,0` as a voter line. The page shows the library text three times, in three output places and not in the red banner: "scs_winset_2d failed: voter_ideals_xy: non-finite value at index 0 (NaN or Inf). All coordinates and numeric inputs must be finite." It names an internal function, gives a position in the flattened list (index 0 for the first value) instead of the line the user typed, and does not echo the entered text. Typing `1e999` gives the same text; `1e308` gives "winset_2d: the shape is too large to represent: weighted distance inf divided by salience weights (1, 1) gives semi-axes (inf, inf). Use larger salience weights or rescale the coordinates to a smaller range." (the second sentence advises a setting the page does not have). The text is shown only because the app does not hide errors; a deployment that turns on Shiny's error sanitising would show a generic message instead (not tested). `1_000` is silently read as 1000.
- **Evidence:** `$S8/work/shiny_cases.py typed` drives the app in-process through the websocket (output in `$S8/work/typed_out.txt`); `$S8/work/s03_run.sh` for the service.
- **Suggested fix:** In `_flat_pairs` and the status quo check, reject non-finite numbers and very large ones with a `ValueError` that names the field and entry (`manual_voters[0]`) and says "enter finite numbers"; in the app, say which line. Also catch `SCSError` in `result_or_error` and show it in the banner.
- **Also affects:** `docs/architecture/application_service_layer.md` ("Invalid ... fields raise `ValueError`"), `hosted_mvp_design.md` ("a non-numeric coordinate produces a clear error banner": true for `abc`, not for `nan`).

### S08-008 [P2, confirmed] Website: library rejections become "unexpected server error" and the cause is not logged
- **Where:** website: `backend/app/main.py:69-77`, `backend/app/simulation.py:29-34`; Q15 / S05c-010.
- **What:** Only `ValueError` is turned into a 400. `SCSError` (S05c-010) and `OverflowError` (negative seed or a seed of 2^64 or more, from `StreamManager`) fall to `except Exception`, which returns a fixed 500 text and raises `HTTPException ... from exc`. FastAPI does not log a handled `HTTPException`, so the cause appears nowhere.
- **Failure scenario:** Each of these requests gets `{"detail":"Competition run failed due to an unexpected server error."}` with HTTP 500, and the server log has no line about the cause: `engine.seat_count` above the number of competitors with `plurality_top_k` (the library says "plurality_top_k_seat_allocation: seat_count must not exceed the number of competitors."); `seed` -1 or 2^64 (`OverflowError: can't convert negative number to unsigned`); bounds of -1e308 and 1e308 (library: "voter_ideals: non-finite value at index 0"). The page cannot send the first (it fixes `seat_count` at 1), but it can send a negative seed (the box has no `min`), which gives the 500 text. After the Q10 library change, a start position outside the box will also come back as `SCSError` and so as this 500.
- **Evidence:** `$S8/work/web_cases1.sh`, `$S8/work/web_cases2.sh`, `$S8/work/s21_errors_cause.py` (causes), `$S8/work/web_logging.py` (the log holds 2 debug lines, none about the cause).
- **Suggested fix:** Map `SCSError` with code "invalid argument" to 400 with the library text; log every other exception with `logger.exception` before returning the 500.
- **Also affects:** library: `StreamManager.__init__` fails before `_destroyed` is set, so `__del__` prints "Exception ignored ... AttributeError: 'StreamManager' object has no attribute '_destroyed'" on a bad seed (Out-of-slice note).

### S08-009 [P2, confirmed] Website: `NaN` and infinity are accepted by the model; one case gives a plain-text 500 that the page cannot read
- **Where:** website: `backend/app/models.py:18-21, 39-42, 77` (plain `float` fields; pydantic accepts `NaN` and `Infinity` unless told not to); `backend/app/static/app.js:107`.
- **What:** Python's JSON reader accepts the tokens `NaN` and `Infinity`. For a field with a `ge` bound, `NaN` fails the check; FastAPI then builds a 422 body that contains `"input": NaN`, cannot write it as JSON (`allow_nan=False`), and the server answers with the plain text `Internal Server Error`. For fields with no bound (bounds, positions, headings) the value reaches the library and gives the generic 500 of S08-008.
- **Failure scenario:** `{"engine":{"step":{"fixed_step_size":NaN}}}` returns HTTP 500, content type `text/plain`, body `Internal Server Error`. The page's `response.json()` then throws and the status line shows the JavaScript engine's own parse message (in node 22: `Unexpected token 'I', "Internal S"... is not valid JSON`; the same engine as Chrome). The page itself cannot send `NaN` (`JSON.stringify(NaN)` writes `null`, which gives the 422 of S08-002), so this is reached through the API only.
- **Evidence:** `$S8/work/web_cases2.sh`; `$S8/work/appjs_harness.js`.
- **Suggested fix:** Use `Field(allow_inf_nan=False)` for all floats, give bounds, positions and headings a sane range (for example plus or minus 1e12), and make the page treat a non-JSON body as "server error <status>".
- **Also affects:** library: `competition_run` accepts a NaN step size with an unhelpful message ("alternative_point[0] is not finite"), see Out-of-slice notes.

### S08-010 [P2, confirmed] Website: with the compiled library missing, the answer is 500, not the intended 503
- **Where:** website: `backend/app/simulation.py:25-35` (`except ModuleNotFoundError`), `backend/app/main.py:71-72`.
- **What:** The library's loader raises `ImportError` (not `ModuleNotFoundError`) when `libscs_api` is not found. Only a missing Python package gives the 503 text.
- **Failure scenario:** `SCS_LIB_PATH` points at a folder without the library: `POST /api/competition/run` returns 500 "Competition run failed due to an unexpected server error.", while `GET /assets/competition_canvas.js` returns 200 (it reads a file and never imports). The visitor sees the generic text, not "SocialChoiceLab is unavailable". The 503 texts also name `SOCIALCHOICELAB_PYTHON_SRC`, a variable Q15 removes.
- **Evidence:** `$S8/work/web_nolib.py` (library missing: 500; package missing in an isolated copy: 503).
- **Suggested fix:** Catch `ImportError`; when the library is installed as a package (Q15) the 503 text should say "the SocialChoiceLab library could not be loaded: <message>".
- **Also affects:** none.

### S08-011 [P2, confirmed] Shiny app: "Export HTML" downloads an empty file when the inputs are in error
- **Where:** library: `app/app.py:210-219`.
- **What:** The download handler raises `ValueError("Cannot export: ...")` inside a generator, after the response headers have been sent.
- **Failure scenario:** With a typed error (`1,x` as a voter line) the click returns HTTP 200, `content-type: text/html`, with a body of 0 bytes, and the browser saves an empty `spatial_voting.html`. The text "Cannot export ..." is never shown. Same for the `nan` case. With good inputs the file is the full 56 KB page.
- **Evidence:** `$S8/work/shiny_download.py` (goes through `GET /session/<id>/download/export_html`).
- **Suggested fix:** Disable or hide the export button while `result_or_error` holds an error, or return a small HTML file that carries the message.
- **Also affects:** none.

### S08-012 [P2, confirmed] The service layer ignores misspelled keys and accepts strings and numbers as booleans
- **Where:** library: `python/src/socialchoicelab/service.py:154-161, 183-196, 259-275`.
- **What:** The request is read key by key and nothing checks for keys that were not read. `overlays` values go through `bool()`.
- **Failure scenario:** A caller who writes `"decison_rule": {"kind": "supermajority", "fraction": 1.0}` gets a simple majority result with no message (the summary shows `"kind": "majority"`). `"overlay"` instead of `"overlays"` gives no overlays. `{"decision_rule": {"kind": "majority", "fraction": 0.9}}` ignores the fraction. `"manual_status_quo"` given with a scenario is ignored. `{"overlays": {"pareto": "False"}}` draws the Pareto set (`bool("False")` is True). `{"fraction": true}` is accepted as 1.0.
- **Evidence:** `$S8/work/s04_run.sh`.
- **Suggested fix:** Reject unknown top-level keys and unknown `decision_rule` keys with the list of allowed keys; require real booleans for overlays and real numbers (not `bool`) for `fraction`.
- **Also affects:** `application_service_layer.md` ("Invalid or missing required fields raise `ValueError`").

### S08-013 [P2, confirmed] The service layer reports `k` from its own formula, not the number the library used
- **Where:** library: `python/src/socialchoicelab/service.py:167-168`.
- **What:** For a simple majority the service calls the library with -1 and writes `floor(n/2) + 1` into the summary itself. Today the two agree (checked for n = 2 to 10, `$S8/work/s10_majority_k.py`), but the number the user reads is not read back from the library.
- **Failure scenario:** If the library changes what -1 means (Q5/Q6 change thresholds and defaults), the summary line and the winset can disagree with no test noticing. No test compares the reported `k` with a winset.
- **Suggested fix:** Pass the computed `k` to the library in both cases, so the number reported is the number used. (This also makes S08-003 the only place `k` is computed.)
- **Also affects:** none.

### S08-014 [P2, confirmed] Website: the competition stream names are copied into the website, and the library offers no public list
- **Where:** website: `backend/app/simulation.py:14-18, 133-135`. Decision: Q15 ("three to check", item 1); Q7 "Implies" repeats the manual edit.
- **What:** The names `competition_adaptation_hunter` and `competition_motion_step_sizes` are defined in C++ (`adaptation.h:15`, `step_policy.h:13`; the experiment runner registers the same two, `experiment_runner.h:85-91`). Neither the C API nor the Python package exposes them (searched `scs_api.h`, `src/c_api/scs_api.cpp`, `python/src/socialchoicelab/*.py`). The website therefore keeps its own list, plus its own `web_voter_generation`.
- **Failure scenario:** The library runs with a manager whose list lacks a name the engine asks for and fails with `SCSError: StreamManager: stream name not in registered set (typo?): "competition_adaptation_hunter"` (checked for each of the two names). Q7 adds `competition_voter_ties` and `competition_adaptation_predator`, Q8 adds draws. The day the library asks for a name the website's list lacks, every run returns the generic 500 of S08-008. Checked by taking one name out of the website's list: HTTP 500, generic text.
- **Evidence:** `$S8/work/s12_streams.py`, `$S8/work/web_stream_rename.py`.
- **Suggested fix:** The new service function (Q15) should create the manager itself. The library should either register every stream a competition run can ask for when it is given a manager without a list, or offer a public function that returns the manager.
- **Also affects:** Q7 "Implies" (the manual website edit is replaced by this).

### S08-015 [P2, confirmed] Website: option lists, defaults and modelling choices that belong to the library are fixed in the website
- **Where:** website: `backend/app/models.py:10-14, 38-42, 62-67`; `backend/app/simulation.py:38-44, 118-130, 140-153, 179`; `index.html:67-78, 113-118, 148-153`. Decision: Q15 (c) and (d).
- **What:** (1) The five option lists equal the values `_competition.py` accepts today, except that the library also has `hunter_sticker` (Q8 replaces it) and the website omits gaussian voters and the step `jitter`. Nothing keeps them equal. (2) The defaults differ from the library's: `fixed_step_size` 2.0 (library 1.0), `max_rounds` 20 (library 10). (3) Voters are drawn by a loop of two `uniform_real` calls per voter. The library has `draw_voters`; for a square box it gives bit-identical voters (checked for 101, 1,000 and 5,000 voters), but it takes one low and one high value for both axes, so the website's different x and y ranges cannot use it. The loop costs 11 ms for 5,000 voters (10,000 calls), so speed is not the issue; the missing per-axis range is. (4) `_normalize_heading` divides by the length; the library already does this (a heading of `[300, 0]` gives the same run as `[1, 0]`), so the copy changes nothing and can only drift. (5) The distance is fixed in the website as `DistanceConfig([1.0, 1.0])` because the library's own default has one weight and fails for 2D data (S05d-006).
- **Failure scenario:** When the library changes an option (Q8), a default or the heading rule, the website silently differs; a value the library adds cannot be chosen on the page. For (4), no difference in results was found, so this is design risk, not a wrong number.
- **Evidence:** `$S8/work/s18_voters.py`, `$S8/work/s16_heading.py`, `$S8/work/s20_heading_overflow.py`.
- **Suggested fix:** In the Q15 service function, take the library's lists and defaults (a public function that returns the allowed values), add a per-axis range to the voter drawing, and drop `_normalize_heading`.
- **Also affects:** none.

### S08-016 [P2, confirmed] Website: a second copy of the `HTMLWidgets` stand-in, and the page calls its underscore functions
- **Where:** website: `backend/app/static/index.html:8-27`, `backend/app/static/app.js:81-93`. Library: `plots.py:399-412` (`_htmlwidgets_stub_script`). Decision: Q15 (a) and (b).
- **What:** The page defines its own `window.HTMLWidgets` with `widget`, `_hasWidgets` and `_init`. The library's stand-in has `widget` and `_init` only, and replaces `HTMLWidgets` unconditionally; the website's keeps an existing one (`||`) and adds `_hasWidgets`. The library script uses only `HTMLWidgets.widget` (`competition_canvas.js:2460-2461`). `_init` and `_hasWidgets` are private names in a stand-in, not an interface the library publishes. Q15 "Implies" covers where the page gets the library scripts from, not this stand-in.
- **Failure scenario:** If the library's player starts to use another `HTMLWidgets` member, or the library's own stand-in changes how `_init` calls the factory, the website keeps the old behaviour with no warning and with no failing test. The 2026-03-25 break (browser_check.txt) went undetected the same way.
- **Suggested fix:** The library should publish one public way to mount the player (the same function that serves the scripts in load order, Q15), and the page should call only that.
- **Also affects:** `competition_canvas.js` (S07d-012 area).

### S08-017 [P2, confirmed] Website: the entered box is never checked against the competitors' start positions
- **Where:** website: `backend/app/models.py:17-29, 74-78`; `backend/app/simulation.py:140-142, 183-191`. Decision: Q10.
- **What:** Q10 "Implies" already says `simulation.py` should pass `request.bounds` to the engine. This adds two things the list does not: the page and model accept a start position outside the box with no message, and the picture the visitor gets today uses a different box from the one entered.
- **Failure scenario:** Bounds 0 to 100 with 5 voters and large steps: competitors stop at x 3.49 to 76.43, y 24.50 to 91.39, the library's box (voters and starts, plus or minus 1), not at the entered 0 to 100 (`project_to_box`). Start position (150, 50) with the box 0 to 100 is accepted and runs (positions x 72 to 151). With a start at (-500, -500) the library box spans x -501 to 96. When the library starts rejecting such a start (Q10), the website gets an `SCSError` and the generic 500 of S08-008 instead of a message.
- **Evidence:** `$S8/work/s15_box.py`.
- **Suggested fix:** Check starts inside the box in the model (400 with the position and the box), and pass the box through the service function once the library takes bounds.
- **Also affects:** Q10 "Implies".

### S08-018 [P2, confirmed] Website tests cannot see a broken page, and a missing library gives a green run
- **Where:** website: `backend/tests/test_api.py:19-21, 37-39, 41-45, 48-51, 101-168, 171-189`; no CI for the website.
- **What:** (1) `test_competition_canvas_asset_serves_js` checks that the file contains the words `competition_canvas` and `HTMLWidgets.widget`; this passes while the script stops with "requires scs_canvas_core.js", so it did not catch the 2026-03-25 break. (2) The three tests at `:101-168` replace `run_competition` with a function that raises, so they prove only the error-to-status mapping (400, 503, 500) for those three classes, not that real failures reach those classes (S08-008, S08-010 show they do not). (3) `test_run_competition_endpoint_returns_trace_shape` checks lengths and that `canvas_payload` is not empty, not a single number. (4) With the library missing, the two library tests are skipped and the run reports 6 passed, 2 skipped, exit code 0 (checked). (5) `test_invalid_configured_socialchoicelab_path_falls_back_to_sibling` fails in the full run because `bootstrap.py:52` returns at once when `socialchoicelab` is already in `sys.modules`, and the earlier trace-shape test imported it; run with `-k "returns_trace_shape or falls_back"` it fails, alone it passes.
- **Failure scenario:** The suite reports green (or one unrelated failure) for a website whose animation does not work and whose answers to bad input are wrong. Not covered at all: the numbers in the response, the model's limits, the page, the scripts, the error texts.
- **Evidence:** `$S8/work/` runs described above; baseline `baseline_website_tests.txt` (7 passed, 1 failed).
- **Suggested fix:** Add the script-loading test Q15 asks for (run the served scripts in `node` with a stand-in and fail on any thrown error), add a response test that compares one field with a direct library call, run the suite in a CI job, and make a missing library a failure (not a skip) in CI.
- **Also affects:** the `httpx` deprecation warning in the baseline (`starlette.testclient` says to install `httpx2`).

### S08-019 [P2, confirmed] App and service tests: nothing runs in CI for the app, and no test checks a number
- **Where:** library: `app/tests/test_app.py:3, 11-18`; `python/tests/test_service.py` (all 12 tests); `.github/workflows/ci.yml:197-198`; `scripts/check-bindings.sh:145`.
- **What:** CI and the local script run `python/tests/` only. `test_app.py` says "so they run in CI" (line 3), which is not true; it also needs `shiny`, which CI does not install. The six app tests cover request building and the scenario filter, never the server function, rendering, the banner, the summary line or the download (S08-007 and S08-011 both sit in those). `test_service.py` runs in CI but checks that keys exist and that one supermajority case gives `k = 4` (0.8 of 5, exact in floating point), not a winset coordinate or a hull point; not tested: a fraction whose product is inexact, `NaN` or infinity, a scenario without a status quo, a bad `manual_status_quo`, a non-dict `overlays` or `decision_rule`, a non-string `scenario_name`, an unknown theme, misspelled keys.
- **Failure scenario:** S08-003, S08-006 and S08-007 are all invisible to the test set that exists.
- **Suggested fix:** Add the checks above to `test_service.py` (a winset bounding box for a fixed input; the 0.56 / 25 case), and add the driver used here (`$S8/work/shiny_driver.py`, websocket through `TestClient`, no server) as a CI test for the app, with `shiny` installed.
- **Also affects:** `hosted_mvp_design.md` ("smoke tests ... run without a server").

### S08-020 [P2, plausible] `Dockerfile` final image installs the development package for CGAL and runs as root; no `.dockerignore`
- **Where:** library: `app/Dockerfile:28-31, 43-49`; no `.dockerignore` at the repository root.
- **What:** (1) The final stage installs `libcgal-dev` (the full development package with headers), where the shared library needs `libgmp10` and `libmpfr6` (CGAL is header-only for this build); the image is larger than needed. (2) No `USER` line, so the app runs as root. (3) Without `.dockerignore`, the build context is the whole repository: 976 MB here, including `build/`, `build17/`, `.venv/`, `.git/`, `agent_conversations/`, and the files `.env` and `.github_token`. They are not copied into the image (only named paths are), but they are sent to the build service. (4) The package install steps and `FetchContent` use the network at build time, with unpinned apt versions.
- **Failure scenario:** A bigger and less hardened image than needed; secrets files sent to a remote builder if one is used.
- **Evidence:** none by running (Docker is not installed): reading only. Context size from `du -sh`.
- **Suggested fix:** Add a `.dockerignore`, drop `libcgal-dev` from the final stage, add a non-root `USER`.
- **Also affects:** none.

### S08-021 [P3, confirmed] Library: the supermajority wording says "0.67 means a two-thirds majority", and the slider default turns it into unanimity at 3, 6 and 9 voters
- **Where:** library: `python/src/socialchoicelab/service.py:171-177`; `app/app.py:90-93`.
- **What:** 0.67 is larger than two thirds, so with 3 voters it needs 3 (all), with 6 voters 5, with 9 voters 7 (two thirds would be 2, 4 and 6). The app opens with three manual voters and the slider at 0.67, so the first supermajority click reads "(k=3)", and the winset is empty.
- **Suggested fix:** Say "0.67 means at least 67 percent of voters, rounded up" and show "k of n" in the summary.

### S08-022 [P3, confirmed] Website page: number boxes silently turn empty into 0, seeds above 2^53 are rounded, empty heading boxes give "no heading"
- **Where:** website: `backend/app/static/app.js:10-12, 25, 41, 47`; `index.html:48`.
- **What:** `Number("")` is 0. An empty seed becomes 0. A typed seed of 9007199254740993 is sent as 9007199254740992 (checked in `node`), so the run is not the run the visitor asked for and cannot be repeated from the typed number. A competitor's heading boxes both emptied are sent as `[0, 0]`, which the library reads as a zero heading, and no message is shown. Competitor names left blank are replaced by "A" and "B" by the page, but the API accepts blank and duplicate names.
- **Evidence:** `$S8/work/appjs_harness.js`.
- **Suggested fix:** Check for empty boxes before sending and say which box is empty; limit the seed in the page to the safe integer range.

### S08-023 [P3, confirmed] Website: a request model that ignores unknown fields and accepts text for numbers
- **Where:** website: `backend/app/models.py` (all models; no `extra="forbid"`, no `strict`).
- **What:** An unknown field (`voter_generation.n_voter`, `engine.also_unknown`) is ignored and the default is used. `"seed": "17"` and `"seed": true` are accepted (true is seed 1). Duplicate and empty competitor names are accepted.
- **Failure scenario:** A caller who misspells a field gets a valid run with the default, with no message.
- **Evidence:** `$S8/work/web_cases2.sh`.
- **Suggested fix:** `model_config = ConfigDict(extra="forbid")` on all models and strict numbers.

### S08-024 [P3, confirmed] Website: summary shows the raw code for the end of the run, and "Final vote shares" are the previous round's
- **Where:** website: `backend/app/static/app.js:64-75`; `index.html:199`.
- **What:** The "Termination" box shows the library code (`max_rounds`, `converged`, `cycle_detected`, `no_improvement_window`). The heading "Final vote shares" shows `final_vote_shares()`, the shares from the last election, held at the positions before the last move (S07b-001); the chart's "Final" frame pairs those shares with the positions after the last move.
- **Suggested fix:** Translate the codes into words; the vote-share part follows S07b-001.

### S08-025 [P3, plausible] Website and app: interactive docs, `--reload`, fixed titles and the `fastapi` range
- **Where:** website: `backend/app/main.py:14-18`, `README.md:50-59`, `backend/requirements.txt:1`, `index.html:184`.
- **What:** `/docs`, `/redoc` and `/openapi.json` are served and linked from the page ("API docs"). The README starts the server with `--reload` (a development switch) and the title says "Local GUI". `requirements.txt` allows `fastapi>=0.116`; in 0.168.3 (the venv) a cross-site POST with `Content-Type: text/plain` is refused (422), but this behaviour was added in a later release and was not checked for 0.116, so whether a visited web page can start runs on a visitor's own local server depends on the installed version.
- **Suggested fix:** Pin `fastapi` to a version that rejects non-JSON bodies, remove the docs link for a public deployment.

### S08-026 [P3, confirmed] Website `requirements.txt` and `README.md` do not match what is used or what the page does
- **Where:** website: `backend/requirements.txt:1-6`, `README.md:16, 23-48`.
- **What:** `pydantic` is imported directly (`models.py:7`) but not listed. `pytest` and `httpx` (test tools) are mixed with run-time packages. `cffi` is listed but not imported by the website (it is the library's own dependency). `numpy` is used. The library is not listed (Q15). The README says the backend provides "a root placeholder page" (line 16); `/` serves the full page. The README's install steps give `pip install -r backend/requirements.txt` only, which leaves the `socialchoicelab` package missing from a clean environment. All pinned ranges contain the versions in the review environment (`fastapi` 0.168.3, `uvicorn` 0.58.0, `numpy` 2.4.6, `pytest` 8.4.2, `httpx` 0.29.0, `cffi` 1.17.1).
- **Suggested fix:** List `pydantic`; split test packages into a second file; update the README with the Q15 change.

### S08-027 [P3, confirmed] App: one bad scenario file stops the whole app from starting, and `render.download` is deprecated
- **Where:** library: `app/app.py:33-50, 205-211`; `app/requirements.txt:4` (`shiny>=1.8,<2`).
- **What:** `_scenarios_with_status_quo()` loads all 34 scenarios when the module is imported. Simulating one failing `load_scenario` (the file is not changed): `import app` raises and no page is served. (The design doc records that two real malformed files once crashed `load_scenario` entirely.) A missing compiled library gives an `ImportError` with a clear text (`SCS_LIB_PATH is set to ... but none of ['libscs_api.dylib'] were found`) at start, not in the page. In `shiny` 1.11.0 (the review environment) `render.download` raises a `ShinyDeprecationWarning` at import; the code comment says `render.download_button` failed to wire in 1.8.0, and the allowed range `>=1.8,<2` includes versions where it may be removed.
- **Evidence:** `$S8/work/s17_import.py`.
- **Suggested fix:** Compute the scenario list lazily or guard each load; check `render.download_button` on the current `shiny`.

### S08-028 [P3, confirmed] Documents state things this stage's code does not do
- **Where:** `docs/architecture/hosted_mvp_design.md` ("What exists": the Dockerfile "builds the C++ scs_api shared library"; "smoke tests ... that run without a server"); `docs/architecture/nontechnical_mvp_design.md:3` ("Draft design, not yet built"; "33 scenarios" where `list_scenarios()` returns 34); `docs/architecture/application_service_layer.md` ("Invalid or missing required fields raise `ValueError`", "Tests ... every validation error"); `app/tests/test_app.py:3` ("so they run in CI"); `app/README.md:12-20` (steps do not say how to install the library); website `README.md:16`.
- **What:** Each statement is false or out of date for the reasons in S08-001, S08-007, S08-012, S08-018, S08-019 and S08-026. Stage 9 reviews documents generally; these are claims about this stage's code only.

## Website and app against Q15

| Where | What is repeated, private, hard-coded or decided outside the library | Status: Implies list / Background / new (finding ID) / not a defect (why) |
|---|---|---|
| website `bootstrap.py:1-66`, `simulation.py:25-35` | Puts `../socialchoicelab/python/src` (or `SOCIALCHOICELAB_PYTHON_SRC`) first on the search path; with the sibling present the website runs the sibling source, not an installed package | Implies list |
| website `main.py:43-62`, `index.html:28` | Reads `competition_canvas.js` out of the library folder; names one script, leaves out `scs_canvas_core.js` | Implies list; Background (the break, browser_check.txt) |
| website `main.py:51, 59, 68-77`, `simulation.py:32` | 503 texts name `SOCIALCHOICELAB_PYTHON_SRC`; only `ValueError` is a 400 | texts: Implies list (variable removed); error classes: new (S08-008, S08-010) |
| website `simulation.py:14-18, 133-135` | Library stream names copied; `web_voter_generation` is the website's own | new (S08-014); Q7 Implies edits the list by hand |
| website `simulation.py:38-44` | `_normalize_heading` repeats what the library does | new (S08-015) |
| website `simulation.py:47-60` | `_padded_range`, `_range_with_origin` | Implies list |
| website `simulation.py:63-115` | `_build_canvas_payload`, including private `_voter_point_color` with a hard-coded fallback colour, `dim_names`, title, palette, trail length | Implies list; Background (four drifts; trail length differs for 31 rounds, 16 against 15, `$S8/work/s14b_payload_diff_31.py`) |
| website `simulation.py:118-130` | Voter drawing loop, per-axis range | new (S08-015): library `draw_voters` gives identical voters for a square box but has one range for both axes |
| website `simulation.py:140-142, 183-191`, `models.py:17-29` | The visitor's box places voters only; competitors are held to the library's box | Implies list (Q10); new instance S08-017 (start outside the box accepted) |
| website `simulation.py:179` | `DistanceConfig([1.0, 1.0])` chosen by the website because the library default has one weight (S05d-006) | new (S08-015) |
| website `models.py:10-14` | Five option lists | new (S08-015); equal to `_competition.py` today except `hunter_sticker` (Q8 removes it; website deliberately leaves it out) |
| website `models.py:38-42, 62-67` | Defaults (`fixed_step_size` 2.0, `max_rounds` 20) differ from the library's (1.0, 10) | new (S08-015) |
| website `models.py:34, 63, 67, 87` | Limits 5,000 voters, 100 seats, 500 rounds, 12 competitors set by the website | not a defect (a front end may limit); missing limits are S08-005 |
| website `index.html:8-27`, `app.js:81-93` | Second `HTMLWidgets` stand-in; page calls `_init` and `_hasWidgets` | new (S08-016) |
| website `app.js:23-62` | Two competitors, one seat, vote share, fixed step, headings always sent | not a defect (page scope); empty-box effects S08-022 |
| website `app.js:64-75` | `payload.termination.reason` and the response field names | not a defect (the website's own response contract); label S08-024 |
| website `simulation.py:192-201` | Reads trace accessors into lists, `.astype(int)` on totals | not a defect (all equal the library, table below) |
| website `simulation.py:204-217` | Response model `termination: dict`; data sent twice (`round_positions` and `canvas_payload.positions`, voters twice) | not a defect (the response is 1.0 MB at the largest run) |
| app `app.py:52-56, 113` | Overlay keys and labels copied from the service (`_VALID_OVERLAY_KEYS`) | not a defect today (equal); a service function that returns the list would remove the copy (P3, not filed) |
| app `app.py:82-94, 112-116` | Rule kinds `majority`, `supermajority` and the slider range 0.51 to 1.0 copied from the service | same as above |
| app `app.py:33-50` | Scenario filter ("has a status quo") repeats a service rule | new (S08-027, with import-time loading) |
| app `app.py:30-31, 186, 218` | Library names used | not a defect: all public (`plots.__all__` contains `render_spatial_voting_html`) |
| app `app.py:122-155` | Text parsing of voters (`float()`) | not a defect as a place for parsing; error handling S08-007 |
| service `service.py:167-168` | Reports `k` from its own formula | new (S08-013) |
| service `service.py:178` | Fraction to `k` | new (S08-003) |
| service `service.py:286-288` | Emptiness from polygons | Q5 Implies; new instance (S08-006) |
| service `service.py:290-296` | `layer_ic`, `layer_preferred_regions` use the local Euclidean circle | Q13 Implies (not re-reported) |

## Response against the library

README request (and 7 further requests in `$S8/work/web_cases*.sh`) through `simulation.run_competition`, against a direct run with the same voters (`scl.competition_run` with the same settings and manager; `$S8/work/s13_compare.py`).

| Response field | Library source | Same? | Finding ID, known ID, or why it is not a defect |
|---|---|---|---|
| `competitor_names` | the request | yes | not a defect |
| `voter_ideals` | `StreamManager.uniform_real`, stream `web_voter_generation` | yes: bit-identical to `draw_voters(lo=0, hi=100)` for the square box | S08-015 for the loop |
| `round_positions` | `trace.round_positions(i)` | yes | not a defect |
| `final_positions` | `trace.final_positions()` | yes | not a defect |
| `round_vote_shares` | `trace.round_vote_shares(i)` | yes | not a defect |
| `round_seat_shares` | `trace.round_seat_shares(i)` | yes | not a defect (seat totals and shares agree, checked) |
| `round_vote_totals` | `trace.round_vote_totals(i)`, `.astype(int)` | yes (each round sums to the voter count, 101) | not a defect |
| `round_seat_totals` | `trace.round_seat_totals(i)`, `.astype(int)` | yes | not a defect |
| `final_vote_shares` | `trace.final_vote_shares()` | yes, but these are the shares at the last election, before the last move | S07b-001 (label S08-024) |
| `final_seat_shares` | `trace.final_seat_shares()` | yes (same remark) | S07b-001 |
| `termination` | `trace.termination()` | yes: `{'terminated_early': False, 'reason': 'max_rounds'}` | S08-024 (raw code in page) |
| `canvas_payload.competitor_names` | `animate_competition_canvas` payload | no: the library appends the strategy ("A (Hunter)") | Q15 Background |
| `canvas_payload.overlays_static` | same | missing in the website | Q15 Background |
| `canvas_payload.trail_length` | same | equal at 30 rounds; 16 against 15 at 31 rounds | Q15 Background |
| `canvas_payload.positions`, `vote_shares`, `rounds`, `seat_holder_indices`, `xlim`, `ylim`, `voters_x`, `voters_y`, `voter_color`, `dim_names`, `title` | same | yes (same payload with the same title, trail and axis names passed) | not a defect; last frame pairs final positions with the previous round's shares (S07b-001) |
| competitor movement (not a field) | engine box | the engine ignores the entered box | Q10 Implies; S08-017 |

## What the user sees when a request fails

| Front end | Input or failure | What the code does | Exact text the user sees | Meets the end-user rule? (finding ID if not) |
|---|---|---|---|---|
| app | Typed non-number (`abc,2`) | `float()` raises, `ValueError` with line number | "Could not run this analysis: Voter line 1 ('abc,2') contains a value that is not a number. Enter two numbers separated by a comma, like '0,0'." | yes |
| app | Wrong separator (`0;0`, tab, space), trailing comma, decimal comma | `len(parts) != 2` | "... Voter line 1 ('0;0') must have exactly two numbers separated by a comma, like '0,0'. Fix that line and try again." | yes (a decimal comma gets the same text; fine) |
| app | Empty text, one voter, empty status quo | service or app `ValueError` | "... 'manual_voters' must be a non-empty list ... Enter at least one point."; "... must contain at least 2 voters ... You provided 1. Add more voters."; "Status quo ('') must be exactly two numbers ..." | yes (the first two use the internal name `manual_voters`) |
| app | `nan`, `inf`, `1e999`, status quo `nan,1` | not caught (`SCSError`) | three output boxes: "scs_winset_2d failed: voter_ideals_xy: non-finite value at index 0 (NaN or Inf). All coordinates and numeric inputs must be finite." (status quo: "scs_winset_2d failed: scs_winset_2d: status_quo coordinates must be finite") | no (S08-007) |
| app | `1e308` | not caught | "scs_winset_2d failed: winset_2d: the shape is too large to represent: weighted distance inf divided by salience weights (1, 1) gives semi-axes (inf, inf). Use larger salience weights or rescale the coordinates to a smaller range." | no (S08-007: advises an unavailable setting) |
| app | Markup in a typed line | escaped in the banner | "Voter line 2 ('<img src=x onerror=alert(1)>,2') contains a value that is not a number ..." (shown as text) | yes |
| app | Export while in error | generator raises after headers | an empty file `spatial_voting.html`, no message | no (S08-011) |
| app | Many voters | computes | no message; page unresponsive for 8.5 s (70 voters), 23 s (100); other visitors wait | no (S08-004) |
| app | Library file missing at start | `ImportError` at import | terminal: "SCS_LIB_PATH is set to '...' but none of ['libscs_api.dylib'] were found there. Check that libscs_api has been built ..."; browser: no page | yes for a developer; none for a visitor |
| app | One scenario file bad | `import app` fails | traceback in terminal, no page | not applicable (S08-027) |
| website | Any 422 (voters 6000, rounds 501, box min = max, empty boxes) | `Error(payload.detail)` with a list | `[object Object]` | no (S08-002) |
| website | Heading for one competitor only (API only) | `ValueError` -> 400 | "Either provide headings for all competitors or for none of them." | partly: says what is wrong and how to fix it, not what was entered (and the page always sends both) |
| website | `seat_count` above the number of competitors (API only) | `SCSError` -> 500 | "Competition run failed due to an unexpected server error." | no (S08-008) |
| website | Seed -1, seed 2^64 or more | `OverflowError` -> 500 | same fixed text | no (S08-008) |
| website | Bounds -1e308 to 1e308 | `SCSError` -> 500 | same fixed text | no (S08-008) |
| website | `NaN` in a field with a `ge` bound (API only) | 422 body cannot be written -> plain 500 | `Internal Server Error` (page: a JSON parse message such as `Unexpected token 'I', "Internal S"... is not valid JSON`) | no (S08-009) |
| website | Library package missing | `ModuleNotFoundError` -> 503 | "SocialChoiceLab is unavailable. Set SOCIALCHOICELAB_PYTHON_SRC to the library's python/src directory." | yes (variable removed by Q15) |
| website | Compiled library missing | `ImportError` -> 500 | "Competition run failed due to an unexpected server error." | no (S08-010) |
| website | Script `scs_canvas_core.js` not loaded (today, always) | page throws | red status line "Competition canvas renderer is not loaded." with the text results shown and an empty chart; browser console: "competition_canvas.js requires scs_canvas_core.js to be loaded first." | partly; Q15 Background (browser_check.txt) |
| website | No connection | `fetch` rejects | "Failed to fetch" | no (says nothing of what to do) |
| website | Start position outside the box | accepted | nothing; run proceeds on the library's box | S08-017 |

## Limits

Measured on a 12-core Mac with load average about 2 to 3; each run under two minutes. Times for the website are in-process through `TestClient` (no network).

| Input | Limit in the page | Limit in the server | Limit in the library | Measured cost at the limit |
|---|---|---|---|---|
| app: number of typed voters | none | none (`app.py:122-155`) | none | 20 voters 0.20 s; 40 1.48 s; 60 5.05 s; 70 8.5 s; 100 23.2 s; 1,000 more than 60 s (stopped); one visitor blocks all others (S08-004) |
| app: voter count with overlays on | none | none | none | 100 voters, all overlays: 23.2 s, 0.53 MB result, 0.59 MB of HTML sent to the browser on every change |
| app: request body or text length | none | Shiny's own message limit (not measured) | none | not measured |
| app: supermajority fraction | slider 0.51 to 1.00 | service: (0.5, 1.0] | `k` from 1 to n | float error S08-003 |
| website: voters | `min=1`, no max | 1 to 5,000 | none | 5,000 voters, 12 competitors, 500 rounds, 100 seats: 1.14 s, 1.0 MB response, 357 MB peak memory |
| website: max rounds | `min=1`, no max | 1 to 500 | none | 500 rounds as above |
| website: competitors | two, fixed | 2 to 12 | none known | 12 as above |
| website: seats | 1, fixed | 1 to 100 (with `plurality_top_k` an error when above the competitors, S08-008) | seats not above competitors for `plurality_top_k` | 100 seats with `hare_largest_remainder`: 1.14 s |
| website: step size, min and max step | `min=0` for the fixed step | at least 0, min not above max | none | 1e308 runs; NaN gives S08-009 |
| website: seed | any number | any integer; negative or 2^64 or more gives 500 | 0 to 2^64 - 1 | seed above 2^53 is rounded by the page (S08-022) |
| website: bounds and positions | any number | min below max; no range | finite only | -1e308 to 1e308: 500 |
| website: competitor name | text box, no limit | none (`name: str`) | none | 6 names of 5,000,000 characters: 30 MB request accepted, 60 MB response, 0.08 s |
| website: request body | none | none | none | 30 MB accepted |
| website: simultaneous requests | none | thread pool (40 threads by default), no queue, no time limit | none | 8 maximum requests together: 2.5 s, 2.4 GB peak; 30 together: 28.8 s, 6.1 GB peak |
| website: interactive docs | link in the page | `/docs`, `/redoc`, `/openapi.json` return 200 | none | not applicable |

## Open questions

1. **Who can reach each front end?** The title says "Local GUI", the README starts the server with `--reload`, `hosted_mvp_design.md` describes a URL for non-technical users, and Q15 calls the website a live project. S08-004 and S08-005 are P1 if strangers can reach either page and P2 or P3 if it stays on one person's computer. Which is intended, and for what date?
2. **What limits should a hosted page set?** A maximum number of typed voters for the app (the cost curve above is the evidence), a maximum request size and name length for the website, and how many runs may go at once.
3. **What does a supermajority fraction mean?** The code reads "at least this fraction of the voters, rounded up" (`k = ceil(f * n)`). Is that the intended meaning, and should the page show "k of n" and say that 0.67 is slightly above two thirds?
4. **Should "Winset empty" in the app mean "no majority can beat the status quo" in the exact sense of Q5?** If so, S08-006 is a defect to fix once the exact function exists; if the label is meant to describe the drawn polygon only, the label should say so.

## Out-of-slice notes

- `winset_2d` takes about 23 s for 100 voters and grows about n^4.5 (even for a simple majority); not related to the weighted case in Q6. Stage 2b.
- `StreamManager.__init__` raises `OverflowError` before `_destroyed` is set, so `__del__` prints an `AttributeError` traceback each time (`_stream_manager.py:58-67`). Stage 5c.
- `competition_run` accepts a NaN step size and fails inside with "alternative_point[0] is not finite", which does not name the step size (S05d-008 area). Stages 3 and 5d.
- `draw_voters` takes one low and one high value for both axes (`_profile.py:394-431`); the website needs one per axis (Q20 is open on the top value). Stage 5d.
- The library's own payload also includes the origin in `xlim` and `ylim` (`_range_with_origin`), so a box far from 0 is drawn small. Stage 7b.
- `competition_run` library default `dist_config` has one weight and fails for 2D data (S05d-006): the website works around it.

## What could not be run

- `app/Dockerfile` build: Docker is not installed; S08-001 rests on the missing source files plus CMake's behaviour on a small project, and the full `cmake -B build` needs network (FetchContent) and CGAL.
- A real browser: not allowed in this stage; the page was exercised in `node` with stand-ins for `document`, `window` and `fetch`, and the Shiny app through its websocket with Starlette's `TestClient` and one real server on 127.0.0.1:8770 (stopped by process id). The review session's own browser check (`browser_check.txt`) is cited for the broken animation.
- Layout checks of `app.css` (for example whether the sticky controls panel hides the Run button on a short screen): needs a browser; no rule in the file hides an error message.
- A second run of the animation (listeners left behind from the first run): needs a browser; see S07d contract on listeners.
- Shiny's error sanitising on a hosting service, and how often the text area sends its value while typing: not tested.
- `fastapi` 0.116 (the lower end of the allowed range): only 0.168.3 is installed, so the content-type behaviour in S08-025 is plausible, not confirmed.

## Tool leads checked

**Service layer**
- From fraction to `k` → S08-003 (0.7 with 10, 0.6 with 5 and 0.55 with 20 are correct; 0.56 with 25 and 371 other pairs are wrong); 0.67 wording at 3, 6, 9 → S08-021; the ends of the range (0.51 with 2 voters gives 2, 1.0 gives n) are correct; majority `k` equals the library's -1 for n = 2 to 10 → S08-013.
- What `_flat_pairs` lets through → `True` and `False` accepted (read as 1 and 0); `NaN`, infinity, huge values accepted by `_flat_pairs` and rejected by the C API with `SCSError` (S08-007); numbers as strings and `np.int64` rejected with `ValueError`; `np.float64` and tuples accepted; two voters at one point, all voters on a line and the status quo on a voter all accepted (and give S08-006 for the line case).
- Scenario path → `dim_names` and voter names are consistent in all 34 bundled files, so the fallback at `:281` is not reachable today (not a defect); no status quo and unknown names give `ValueError`; `""` and a path in `scenario_name` are refused by the allowed-names check before the loader, so S05c-014 is not reachable here.
- `theme`, `overlays`, `decision_rule`, extra keys → S08-012 (an unknown theme gives `ValueError` with the internal name `scl_theme_colors`; not filed separately).
- Promise of plain data → not a defect: 32 combinations are plain, repeatable and leave the request unchanged.
- Winset handle → not a defect: nothing in `fig` depends on the closed handle (the whole result passes `json.dumps(..., allow_nan=False)`).
- Cost → S08-004 (time and size per voter count).
- Tests → S08-019.

**Shiny app**
- Errors that are not `ValueError` → S08-007; import-time library error → S08-027.
- Manual entry parsing → covered in the failure table; `1_000` is read as 1000 (S08-007); blank lines are counted in the line number (correct).
- The slider and the rule → S08-021 (3 voters at 0.67 gives k=3; bundled scenarios give k=4, 4 and 8 for 5, 5 and 11 voters).
- The summary line → S08-006 and S08-007; labels "Pareto set (convex hull)" and "Indifference curves" match what the service draws (Euclidean default, so the hull is the Pareto set; the canvas legend says "Pareto Set").
- The figure in an `iframe` → 68 KB of HTML for a bundled scenario, 0.59 MB at 100 voters with all overlays, rebuilt on every change (S08-004); the download is the same HTML string as the iframe (checked: 56 KB, same function and same calculation). The iframe has no `sandbox` attribute; no typed text reaches the figure today (not filed).
- Import-time work → S08-027.
- Public names → not a defect.
- `Dockerfile` → S08-001 (confirmed), S08-020 (plausible). Wheel contents: the installed package in the review environment contains `competition_canvas.js`, `scs_canvas_core.js`, `spatial_voting_canvas.js`, `utility_surface_canvas.js`, `three.min.js` and all 35 scenario files (checked), so the final image has them; Python 3.11 satisfies `requires-python >= 3.10`.
- `requirements.txt` and `README.md` → S08-027 (shiny range and deprecation); README does not say how to install the library (S08-028).
- Tests → S08-019.

**Website backend**
- The three items Q15 leaves unverified → stream names S08-014; option lists S08-015; voter generation S08-015.
- The box → Q10 Implies and S08-017 (demonstrated for each of the three boundary policies, `$S8/work/s15_box.py`).
- Two managers from one seed → the voter stream and the competition streams are independent (different stream names give different draws; the same seed and the same stream name give equal draws in two managers); same seed with more voters keeps the first voters; seed range: negative and 2^64 or more give 500 (S08-008), `true` is seed 1, `2.0` is accepted, `1.5` is a 422, `"17"` is accepted (S08-023).
- Headings → library normalises headings itself (S08-015); a zero heading is passed as zero; a heading for one competitor gives 400. A heading of 1e200 overflows in both the website and the library (the library gives the same run as the website's zero heading), so the website adds no difference.
- Numbers the model lets through → S08-009 (NaN and infinity), S08-023, S08-008; a step size of 0 runs (competitors never move); `min_step_size` above `max_step_size` is refused even when `kind` is `fixed` and ignores both (a 422 for a field that has no effect; not filed); two competitors at the same point run (Q7); `seat_count` above the competitors gives 500 (S08-008); empty and duplicate names accepted (S08-022, S08-023).
- The response → table above; no difference except those in Q15 Background.
- Errors → S08-008, S08-009, S08-010.
- Limits and exposure → S08-005, S08-025.
- Serving files → `FileResponse` reads the library file on each request, sets a content type and cache headers; missing file gives 503 (checked in the isolated copy); `scs_canvas_core.js` has no route (Implies list).
- `backend/requirements.txt` → S08-026.

**Website page**
- A failed request on the screen → S08-002 (422), S08-009 (non-JSON), no connection ("Failed to fetch"), empty number boxes (S08-022); exact texts in the failure table (`$S8/work/appjs_harness.js`).
- The inline script → S08-016.
- What the page hard-codes → Q15 table; limits in the `<input>` elements: `min` only, no `max` (S08-002).
- The summary → S08-024.
- Drawing → private `_init` and `_hasWidgets` (S08-016); a second run (listeners and animation loop left from the first run) could not be run without a browser (S07d contract); width and height: 620 px below 720 px width, otherwise 760.
- Names → `textContent` for the text panels; names reach the canvas only as JSON through the library's player (S07d contract: never parsed as HTML); no HTML string is built in the website, so S07a-004 has no reach here.
- `app.css` → no rule hides an error message or a control (layout not checked in a browser).

**Website tests**
- The failure at `test_api.py:171` in the full run → `bootstrap.py:52` returns early once an earlier test has imported the library (S08-018).
- The stand-in tests at `:101-168` → S08-018 (2).
- `_socialchoicelab_available` and the `skipif` marks → S08-018 (4).
- What no test covers → S08-018, S08-019; nothing runs the website tests automatically; the library CI runs `python/tests` only.
