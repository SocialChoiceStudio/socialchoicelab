# Stage 10 check of stage_07b_competition_surface_bindings.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 3

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S07b-001 | P1 | CONFIRMED | P1 | Final frame has moved positions with the last election's shares; my own vote count disagrees (49.5% vs 44.6% shown). |
| S07b-002 | P1 | CONFIRMED | P1 | Python page builders paste names and titles raw; a name with `</script><script>` adds a live script element. R escapes. |
| S07b-003 | P1 | CONFIRMED | P1 | `winset_max` ignores voters; time per winset grows about n^3 (0.16 s, 0.9 s, 6.7 s for 11, 21, 41 voters); each winset built twice. |

### S07b-001 [P1] The "Final" frame shows positions after the last move with vote shares and seats from before it
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/plots.py:942-947 (and 561-566 in 1D); R copies in r/R/competition_canvas.R as cited. Not moved.
- **How I tried to refute it:**
  - Reachable: the frame is built for every animation, with no option to skip it.
  - Really wrong: I counted plurality votes myself with numpy at each round's positions and at `final_positions()`. Rounds 1 to 3 match the shown shares exactly. The final positions do not.
  - Allowed: Q34 (last frame) is unanswered; it lists options, so the behaviour is an open decision, not an approved one. Not decided work.
  - Severity: wrong numbers shown on the last frame of every moving run, in both languages (R by reading, same accessors). P1 fits.
- **Independent check:** /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s07b_competition_surface_bindings/final.py, output final.out. 101 random voters, 3 aggregators, 3 rounds. Frame shares: 0.416/0.396/0.188, 0.436/0.366/0.198, 0.446/0.307/0.248, and Final 0.446/0.307/0.248 (same as round 3). My count at the final positions: 0.495/0.228/0.277.
- **Differences from the report:** none. The report's own numbers were from other runs; mine differ but show the same effect.
- **Duplicates and related:** S02d-008 states the cause in the core (P2). S03c, S04d, S04e, S05a mention it. S07b-001 is the visible effect. Q34 holds the decision.
- **Note for the fix plan:** wait for the Q34 answer; option (a) fixes the core.

### S07b-002 [P1] Python writes names and titles into the competition and surface pages without escaping; R escapes
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/plots.py:424 (`json.dumps`), 434 (title in `<title>`), 456 (payload inline); surface builder at 1612-1613, 1618, 1641 (surface title goes through `str()`, not escaped).
- **How I tried to refute it:**
  - Reachable: names, titles and axis labels come from the caller; a loaded `.scsview` file passes its payload to the same builder (by reading, plots.py:1262-1265).
  - Did the break-out really happen: I counted `<script>` openers in the produced HTML. Normal page: 4. With the evil name: 5; evil title: 6; evil axis label: 5. The raw text `</script><script>alert(1)` is in the file. No browser used.
  - Surface page: normal 4, with evil title and axis label 7, raw break-out and raw `<title>` present.
  - R: the widget JSON has `<\/script>` escaped; my check found no raw break-out. R is safe for this text, as the report says.
  - Allowed: Q37 is unanswered; it lists the escape as the usual choice. Not a decided behaviour.
- **Independent check:** work/s07b_competition_surface_bindings/xss.py, surf.py, xss.R with outputs xss.out, surf.out, xss_R.out. Lines: "normal 4 evil name 5 True", "evil title 6 True", "4 7 True True", R "rawbreak in tag html: FALSE".
- **Differences from the report:** none found. I did not re-run the non-string title TypeError.
- **Duplicates and related:** S07a-004 (the builder `_html_from_payload` in slice 7a); S07a-006 (`<!--<script>`). Q37.
- **Note for the fix plan:** escape `</`, `<!--` and the line separators in the JSON, and HTML-escape the title; add tests in both languages.

### S07b-003 [P1] `winset_max` does not count voters; each winset is also built twice
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** python/src/socialchoicelab/plots.py:1042-1050 (guard, seat holders x frames only), 1073-1102 (two export calls); src/c_api/scs_api.cpp:1753-1775 (each call runs `scs_winset_2d`, the full build, then destroys it). R equivalent at competition_canvas.R:643-670 (by reading).
- **How I tried to refute it:**
  - Guard: read it. `n_voters` is not in the sum. Confirmed.
  - Cost: I timed `animate_competition_canvas(compute_winset=True)` with 2 frames, one seat holder each, random voters: 11 voters 0.16 s, 21 voters 0.91 s, 41 voters 6.67 s. That is roughly n^3 growth (41 voters is 7.3 times 21 voters; the report said n^4 for one winset, which is a little steeper than I measured, the direction is the same).
  - Extrapolation: 100 rounds with 41 voters is about 101 winsets and about 11 minutes, under a limit of 1000 that stays silent. This is an estimate; I did not run it.
  - Double build: both calls pass through `scs_winset_2d` from scratch (lines 1753-1754 and the C wrapper). Confirmed by reading.
  - Allowed: no contract or owner decision covers this guard. Severity: ordinary input leads to a long hang with no warning, in both languages. P1 is fair; it could be argued P2 as a performance issue, I keep P1.
- **Independent check:** work/s07b_competition_surface_bindings/ws.py, output ws.out.
- **Differences from the report:** the report's exponent (n^4) and its time figures (1.62 s at 41 voters) differ from mine (6.67 s for two winsets, so about 3.3 s each with the double build); machine and sample setup differ. The defect is the same.
- **Duplicates and related:** S06d-0xx tests use tiny limits and do not cover this (stage_06d_competition_canvas_tests.md:129). Winset speed in the core is Q5/Q6 work.
- **Note for the fix plan:** put n_voters in the guard and add a single-call export in the C API.
