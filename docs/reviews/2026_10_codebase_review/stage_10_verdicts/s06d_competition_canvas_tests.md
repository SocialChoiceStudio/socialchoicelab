# Stage 10 check of stage_06d_competition_canvas_tests.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 10

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S06d-001 | P1 | CONFIRMED | P1 | All canvas fixtures use two stickers, one seat, 2 rounds; frames are identical. |
| S06d-002 | P1 | CONFIRMED | P1 | Five injected faults (frames, shares, voters swapped, winset k, axis limits) pass all canvas tests in Python; voter swap also passes in R. |
| S06d-003 | P1 | CONFIRMED | P1 | Removing the trace-metric default for IC and winset passes all 42 Python tests but changes the payload. |
| S06d-004 | P1 | DECIDED | none | The Euclidean stDist and the missing payload stats are listed under Q13 "Implies", including the tests. |
| S06d-005 | P1 | CONFIRMED | P1 | With 3 or 4 sites the canvas returns 1 Voronoi cell; the 2-site fixture cannot show it. |
| S06d-006 | P1 | PARTLY | P2 | The false-empty numbers reproduce but are decided under Q5; the new defect is only the missing empty-winset test. |
| S06d-007 | P1 | CONFIRMED | P1 | Python writes bare NaN for an empty 1D winset; R cannot load that file. |
| S06d-008 | P1 | CONFIRMED | P1 | R default-size widget saves width {} and the loaded widget fails to render. |
| S06d-009 | P1 | CONFIRMED | P1 | Odd or matrix voters are accepted without checks and read differently in R and Python. |
| S06d-010 | P1 | CONFIRMED | P1 | With zero rounds R gives labels "Round ", "Final" for one frame; Python gives "Final". |

Work folder: /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s06d_competition_canvas_tests/ (scripts m09chk.py, vor.py, q5.py, e1d.py, e1d.R, dsz.R, vsh.py, vsh.R, z.py, z.R, rtests.R; mutated copies m_*, rcopy, rlibm).

### S06d-001 [P1] All ten fixtures are one static run
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/tests/test_competition_canvas_{1d,ic,save_load,voronoi,winset}.py and r/tests/testthat/test_competition_canvas_*.R fixtures (same lines as the report).
- **How I tried to refute it:** grep for strategy kinds, max_rounds, seat_count and StreamManager across all ten files. Only "sticker", seat_count 1, max_rounds 1 or 2, fixed step; no StreamManager. No moving fixture exists. Frame reversal and share reversal faults (see S06d-002) pass because frames hold identical data.
- **Independent check:** by reading and by the mutation runs in S06d-002 (M01, M02 pass).
- **Differences from the report:** none.
- **Duplicates and related:** S06d-016 and S06d-020 (fixture copies), S02d-001 to S02d-004 are the engine findings it cannot show.
- **Note for the fix plan:** add one moving, multi-seat fixture per language.

### S06d-002 [P1] No assertion checks a payload value
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** all ten test files.
- **How I tried to refute it:** copied python/src/socialchoicelab to my folder and injected faults in plots.py, then ran the five Python canvas test files with that copy first on PYTHONPATH. Baseline 42 passed. Injected: M01 positions reversed, M02 vote_shares reversed, M03 voters_x/voters_y swapped, M07 winset_k forced to -1, xlim/ylim swapped (my C02 label, report's M14). All five: 42 passed. For R I copied r/, swapped voters_x to read the y values, installed to my own library, and ran the five R files: 41 tests, 0 failures (baseline the same).
- **Independent check:** m_M01, m_M02, m_M03, m_M07, m_C02 folders; rtests.R with R_LIBS=rlibm first. Output "42 passed" per fault, and R failed 0 in every file.
- **Differences from the report:** I checked 5 of the 16 faults, not all 16; the count "15 of 16" is not independently reproduced. M01 and M02 pass partly because the fixture frames are identical (S06d-001).
- **Duplicates and related:** S06d-001, S06d-003.
- **Note for the fix plan:** value assertions with hand-computed expected numbers.

### S06d-003 [P1] Overlays following the run's metric are untested
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** plots.py:863-868 sets ic, winset and voronoi dist configs to the trace's config; the Voronoi default-metric test is python test_competition_canvas_voronoi.py:101-120.
- **How I tried to refute it:** looked for a test that would see the default. Removed lines 863-866 (M09) and, separately, 865-866 (M08, winset only) in a copy. Both leave 42 of 42 Python tests passing. With a Manhattan trace, the unmutated code gives a 4-vertex IC and a 5-point winset ring; M09 gives a 16-point round IC; M08 gives a smooth Euclidean winset ring. So the payload really changes without any test noticing.
- **Independent check:** m09chk.py run against the repository code, m_M09 and m_M08 (output "ic ring len 2" against 16, and different winset rings).
- **Differences from the report:** none.
- **Duplicates and related:** S02a-003 (not reachable by any canvas test).
- **Note for the fix plan:** Manhattan and weighted runs without passing any dist_config.

### S06d-004 [P1] Statistics panel uses Euclidean distance
- **Verdict:** DECIDED
- **Severity after check:** none
- **Where it is now:** r/inst/htmlwidgets/competition_canvas.js:2320-2323 (stDist, comment says it ignores the metric) and :1953-1975 (1D, Math.abs); neither payload builder has a stats field.
- **How I tried to refute it:** read owner_questions.md Q13. Its Implies list names exactly these JS lines, the payload addition in `animate_competition_canvas`, and the test "payload stats equal core calculate_distance values for a Manhattan and a weighted trace, in 2D and 1D".
- **Independent check:** by reading the lines above. I did not recompute the report's 0.857 against 1.281 numbers.
- **Differences from the report:** none on the facts; the finding restates decided work (Q13), so it is not a new defect.
- **Duplicates and related:** S07d (stDist row), Q13.
- **Note for the fix plan:** goes with the Q13 work.

### S06d-005 [P1] The Voronoi fixture hides S02b-004; no co-located test
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** voronoi tests as reported; plots.py Voronoi block around 1143-1165.
- **How I tried to refute it:** ran compute_voronoi through animate_competition_canvas with my own voters (4 voters) and four site sets. Two sites: 2 cells. Sites (0,0),(2,0),(0,2): 1 cell (candidate 0). Four box corners (0,0),(2,0),(2,2),(0,2): 1 cell. The existing assertion (one entry per competitor) would fail on the 3 and 4 site cases. Co-located (0.1,0.1),(0.1,0.1),(0.6,-0.5): 3 cell entries (two identical) and vote shares 0.75, 0.0, 0.25, so the second competitor gets zero.
- **Independent check:** vor.py. Output lines "(3, 1, [0], ...)" and "(4, 1, [1], ...)".
- **Differences from the report:** the co-located behaviour is decided work under Q7 (shared cell, random tie break); only the missing tests are new. The S02b-004 part is the core bug, stated in S02b-004.
- **Duplicates and related:** S02b-004 (cause), Q7.
- **Note for the fix plan:** add 3-site and 4-corner cases to the Voronoi tests.

### S06d-006 [P1] Empty and near-empty winsets are never tested
- **Verdict:** PARTLY
- **Severity after check:** P2
- **Where it is now:** plots.py:1082-1084 (empty winset appended as None); canvas tests never reach it.
- **How I tried to refute it:** built a Plott-symmetric 5-voter set (one voter at the status quo, two opposed pairs, one voter rotated by delta) with the seat holder at the status quo. delta 0.03: absent at 64 samples, present at 256 and 1024. delta 0.01: absent at 64 and 256, present at 1024. delta 0.003: absent at all three. delta 0: absent (correct). These match the report and the numbers in Q5.
- **Independent check:** q5.py.
- **Differences from the report:** the false-empty behaviour is the Q5 decision (exact emptiness, core change), so not a new defect. What remains new is the missing canvas test for the empty branch, which fits P2 (untested branch).
- **Duplicates and related:** Q5, S05d-011, S05a-017.
- **Note for the fix plan:** add canvas tests after the Q5 core change.

### S06d-007 [P1] Python file with empty 1D winset cannot load in R
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** plots.py:532 and :719; r/R/competition_canvas.R:822.
- **How I tried to refute it:** built a 1D run with the seat holder at the median voter (empty winset), saved with payload_path in Python, loaded in R. The file holds `"lo": NaN`, strict JSON parsing fails, and `load_competition_canvas` errors with "lexical error: invalid char in json text". The R-saved file writes `"lo":"NaN"`.
- **Independent check:** e1d.py then e1d.R (output "try-error", "lexical error").
- **Differences from the report:** none.
- **Duplicates and related:** S07b section on missing values (same cause, stated more fully there), S06d-008, S06d-021.
- **Note for the fix plan:** write null in both languages.

### S06d-008 [P1] R default-size widget cannot render after load
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/competition_canvas.R:797-798 and :830-831.
- **How I tried to refute it:** saved a default-size 2D widget and loaded it. The file contains `"width":{},"height":{}`, the loaded widget has width and height as empty lists, and `htmltools::as.tags` fails with "missing value where TRUE/FALSE needed". The original widget and a load with width=900L, height=400L both render.
- **Independent check:** dsz.R.
- **Differences from the report:** none.
- **Duplicates and related:** S07b missing-values section (names the cause: jsonlite writes NULL as {}).
- **Note for the fix plan:** treat an empty size as missing and write null.

### S06d-009 [P1] Malformed voters accepted and read differently
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** plots.py:950-952; r/R/competition_canvas.R:537 with .flat_to_xy.
- **How I tried to refute it:** passed odd length 5: Python gives voters_x of 3 and voters_y of 2 numbers, R gives 2 and 2. A 3 by 2 matrix (rows 0,1 / 2,3 / 4,5): Python reads by rows (x 0,2,4; y 1,3,5), R reads column by column (x 0,4,3; y 2,1,5), no error in either. A 3 by 3 matrix is accepted by both.
- **Independent check:** vsh.py and vsh.R.
- **Differences from the report:** the 3 by 3 R numbers depend on the matrix contents; with my matrix R gave x 0,2,4,6 and y 1,3,5,7 (last value dropped), not the report's list. The cross-language difference stands. The matrix reading is also the open question Q38 (unanswered), so that part is an open question, not decided.
- **Duplicates and related:** S05a-001, S05a-014, S05d-003, Q38.
- **Note for the fix plan:** validate length and shape in both languages.

### S06d-010 [P1] Zero-round run gives different frames in R and Python
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/competition_canvas.R:165 and :540; plots.py:563 and :944.
- **How I tried to refute it:** ran a two-sticker run with max_rounds=0 in both. R rounds are "Round ", "Final" with 1 position set and 1 vote-share set. Python rounds are "Final" with 1 and 1. Both runs are accepted by the engine.
- **Independent check:** z.R and z.py.
- **Differences from the report:** none. I did not run the player either; the effect of the extra label is unknown.
- **Duplicates and related:** S07b frame-label table.
- **Note for the fix plan:** build labels with sprintf over seq_len; test zero rounds.
