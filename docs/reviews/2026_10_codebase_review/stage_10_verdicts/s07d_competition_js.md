# Stage 10 check of stage_07d_competition_js.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 3

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S07d-001 | P1 | CONFIRMED | P1 | Area panel sums per-holder winsets; 7.2931 shown against a union of 3.42 (own run). Q35 is still open. |
| S07d-002 | P1 | CONFIRMED | P1 | R browser JSON has null; JS shows "0.0000" for R and "empty" for Python (own run). |
| S07d-004 | P1 | CONFIRMED | P1 | A 3-seat run won by one competitor shows "Seats: 1"; frame 0 count is never updated (own run). |

### S07d-001 [P1] "Win Set / Area" adds the areas of all seat holders
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/inst/htmlwidgets/competition_canvas.js:2416-2443 at cbeb486 (same lines as the report). The Python copy is the same text.
- **How I tried to refute it:**
  - Checked the loop by reading: every entry of getCompetitionOverlayEntries(..., "winsets") adds its polygons to one totalArea (lines 2422-2439). No union is taken.
  - Checked whether the winsets of different holders really overlap, with my own 200,000-point Monte Carlo union (own LCG, own point-in-polygon with holes by even-odd), not the reviewer's script.
  - Checked that the panel text is the plain sum: I read the "Area" row text from a fake canvas that records fillText.
  - Checked Python and R payloads: identical numbers in both.
  - Looked for an owner decision: Q35 asks exactly this and has no answer yet. So this is an open question about what the number should mean, but the behaviour (a sum larger than the shaded area, label not saying "sum") is real.
- **Independent check:** /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/h.js (node stand-in for document and canvas), /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/t2.js, output /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/out/t2.txt. Lines that decide it: "m2d_hare frame 0 ... Area 7.2931 / per-holder areas 2.1215, 1.8802, 3.2914 sum 7.2931 / MC union 3.418"; "m2d_moving 4.1422 vs 2.508"; "m2d_chebyshev 4.0716 vs 2.465". Same for py and r payloads.
- **Differences from the report:** none in the numbers (my union values match: 3.42, 2.51, 2.47). Minor: Q35 is unanswered, so under the rubric the fix is an owner choice (union, per holder, or labelled sum), not a plain bug fix.
- **Duplicates and related:** Q35 (owner question created from this finding). No other report has it.
- **Note for the fix plan:** wait for the Q35 answer; the cheapest safe step is to label the number as a sum.

### S07d-002 [P1] Empty 1D winset: R shows "0.0000", Python shows "empty"
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** competition_canvas.js:1718 (band) and :1985 (stats row), unchanged.
- **How I tried to refute it:**
  - First suspected the saved R file was the source: the R .scsview file stores the string "NaN", not null, so the saved-file path does not give "0.0000". The report is right that the browser form is different, so I built that form myself.
  - Built the R widget for the same one-competitor empty-winset scenario in my own R script and serialised with htmlwidgets:::toJSON2(w$x), which is what the browser receives. The file has "lo":null,"hi":null.
  - Loaded the Python payload (literal NaN, read as a number by JS) and the R payload (null) into the same JS and read the stats text.
  - isNaN(null) is false in JS (printed in my script).
- **Independent check:** /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/run_empty.R (R, writes out/m1d_empty_winset.browser.json), /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/t5.js, output /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/out/t5.txt. Decisive lines: "python(NaN) ... [ 'Length', 'empty' ...]" and "R(null) ... [ 'Length', '0.0000' ...]".
- **Differences from the report:** the .scsview file saved by R does not have null (it has the string "NaN"), so the symptom applies to a live R widget, not to a reloaded saved file (that is S06d-007/008, a different failure). Everything else matches.
- **Duplicates and related:** S06d-007 (NaN encoding, the cause on the builder side); S06d-008.
- **Note for the fix plan:** use Number.isFinite on lo and hi, or send an explicit empty marker.

### S07d-004 [P1] The legend line "Seats: N" is the number of seat holders in frame 0
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** competition_canvas.js:1225-1232 (1D) and :1499-1505 (2D), unchanged. Builders: python/.../plots.py:650 and r/R/competition_canvas.R:256 use which(st > 0), so holders are unique competitors.
- **How I tried to refute it:**
  - Checked the builders: the field is a list of distinct competitors with seats above 0, and no seat count field is in the payload (key search for "seat" finds only seat_holder_indices).
  - Built my own run, not the reviewer's: 3-seat Hare, two competitors, 14 voters at competitor 0 and 1 at competitor 1 (Python, animate_competition_canvas). The trace seat totals are [3, 0] each round, and seat_holder_indices is [[0],...].
  - Read the legend text from the fake canvas: "Seats: 1" for a 3-seat run.
  - Changed the later frames in a copy of the payload so the holder count differs from frame 0 and drew frame 3: it still reads the frame 0 value ("Seats: 2" with one holder in frame 3).
  - Q36 is unanswered, so the intended text is open; the number as shown is still not the number of seats.
- **Independent check:** /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/run_dom.py (own scenario, scen/dom.json), /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/t3.js, output /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07d_competition_js/out/t3.txt: "seat_holder_indices [[0],[0],[0],[0],[0]]", "[ 'Seats: 1' ]", and the stale case "[ 'Seats: 2' ]". Trace seat totals [3,0] are in out/dom.meta.json.
- **Differences from the report:** none. The scenario name differs (mine is "dom") but the result is the same.
- **Duplicates and related:** Q36 (owner question created from this finding). No other report has it.
- **Note for the fix plan:** wait for the Q36 answer; either send seat_count in the payload or relabel as "Seat holders" and update per frame.
