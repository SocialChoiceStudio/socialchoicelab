# Stage 10: adversarial check of every P0 and P1 finding

Models: Opus for the C++ core, the C API and the Copilot findings (9 reports, 41 findings); Sonnet for the rest (23 reports, 117 findings).   Checked at: `socialchoicelab` cbeb486, `socialchoicestudiowebsite` 03d9c52.   Date: 2026-12-18.

One checker per report (32 checkers, run as one background workflow) tried to prove each P0 and P1 finding of its report wrong. The owner chose one checker per report in place of the planned one per finding. The prompt is `prompts/stage_10_verification.md`. Each checker's full verdicts, with what it tried and the output that decided each one, are in `stage_10_verdicts/<report>.md`. The checkers' own scripts are in the scratch folder `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/<report>/`, which may be cleared; the verdict files quote the deciding lines.

This file was assembled by the review session from the checkers' structured results. The "one line" texts are the checkers' own words.

## Summary

- **158 findings checked** (15 rated P0, 143 rated P1). Every one has a verdict. **None was refuted outright.**
- **Verdicts:** 107 confirmed as rated; 37 confirmed with a different severity; 6 partly right (a defect is there, but the finding states it wrongly in a way that matters); 5 real but already decided work under an owner answer; 3 fixed (the three early fixes of `01f5aba` hold); 0 refuted; 0 not verified.
- **Severity after the check:** 11 P0, 100 P1, 41 P2, 2 P3, 4 none (the three fixed, and one that is wholly decided work). Before: 15 P0, 143 P1.
- **How checked:** 144 by the checker's own run, 14 by reading only (S02d-005, S03b-005, S04d-003, S04f-007, S05a-009, S05b-002, S05d-005, S06b-006, S06d-001, S06d-004, S07c-001, S09d-001, S09d-005, S09d-007: cases that need a second compiler, another processor type or a browser, and cases where the text of a test or document settles the point).
- **The 11 P0 findings that stand:** S02b-002, S03b-001, S05a-001, S05a-002, S05b-001, S05b-002, S05b-003, S05b-004, S05c-001, S05d-001, S06b-001.
- **Most of the downgrades are of one kind:** a finding of the form "no test covers X" (Stages 4 and 6) or "a document or demo is wrong" (Stage 9) was rated P1 by its reviewer and is P2 under the rubric's table, where a missing test or a wrong document is P2 or P3. The defect behind each one is confirmed.

## Notes from the review session

- **Spot check.** The review session re-ran one confirmed P0 itself, S02b-002 (the Yolk), through the C API on three right triangles whose true Yolk is the inscribed circle: 3-4-5 (true radius 1), 6-8-10 (true radius 2) and a thin 10-by-1 triangle (true radius 0.475). `scs_yolk_2d` returned the voters' centroid as the centre each time, with radius 1.333, 2.667 and 3.333. Script: `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/recheck/yolk.cpp`. The repositories were checked after the run: no file changed in either, and no process was left running.
- **Where the checkers and earlier coordinator notes differ.** For Stage 9 the review session had kept S09a-001, S09a-002, S09a-003, S09c-001 and S09d-004 at P1 under that stage's own severity rule (a document or demo that tells a reader something that fails). The checkers applied the rubric's table and rate all five P2. The facts are agreed in every case; Stage 11 decides the level.
- **S08-004 and S08-005** are P1 only if strangers or invited users can reach the pages; that is owner question Q49, unanswered. The checkers rate them P2 until it is answered.
- **A limit of the scratch setup.** `env.sh` set `DYLD_LIBRARY_PATH` to the Release build, so a C API test compiled with the memory-check option still loaded the Release `libscs_api`. Memory-check runs through the C API therefore showed errors without source lines (noted by the S03c checker). Runs against the C++ headers were not affected.
- **Not settled by running:** compiler-dependent draw order (S02d-005, S03b-005, SCP-004) needs a second compiler, which is not installed; several overflow cases (S03a-003, S03a-004, S03b-002, S03c-004, SCP-003) need 8 to 32 GB of memory. These were checked by reading the code.

## Counts

| Verdict | Count |
|---|---|
| CONFIRMED | 107 |
| CONFIRMED_SEVERITY_CHANGED | 37 |
| PARTLY | 6 |
| DECIDED | 5 |
| FIXED | 3 |
| REFUTED | 0 |
| NOT_VERIFIED | 0 |

| Rated to after check | Count |
|---|---|
| P0 to P0 | 11 |
| P0 to P1 | 1 |
| P0 to none | 3 |
| P1 to P1 | 99 |
| P1 to P2 | 41 |
| P1 to P3 | 2 |
| P1 to none | 1 |

| Report | Model | Checked | Confirmed as rated | Changed, partly, decided or fixed |
|---|---|---|---|---|
| `stage_02a_core_rng_preference.md` | Opus | 5 | 4 | 1 |
| `stage_02b_geometry.md` | Opus | 6 | 4 | 2 |
| `stage_02c_aggregation.md` | Opus | 4 | 3 | 1 |
| `stage_02d_competition.md` | Opus | 6 | 5 | 1 |
| `stage_03a_helpers_geometry.md` | Opus | 6 | 5 | 1 |
| `stage_03b_geometry_aggregation.md` | Opus | 6 | 6 | 0 |
| `stage_03c_rng_competition.md` | Opus | 5 | 5 | 0 |
| `stage_03h_header_contract.md` | Opus | 1 | 1 | 0 |
| `copilot_findings.md` | Opus | 2 | 2 | 0 |
| `stage_04a_core_preference_tests.md` | Sonnet | 5 | 5 | 0 |
| `stage_04b_geometry_i_tests.md` | Sonnet | 4 | 0 | 4 |
| `stage_04c_geometry_ii_tests.md` | Sonnet | 2 | 2 | 0 |
| `stage_04d_aggregation_competition_tests.md` | Sonnet | 12 | 8 | 4 |
| `stage_04e_c_api_tests_i.md` | Sonnet | 6 | 0 | 6 |
| `stage_04f_c_api_tests_ii.md` | Sonnet | 7 | 1 | 6 |
| `stage_05a_r_code.md` | Sonnet | 10 | 8 | 2 |
| `stage_05b_r_c_glue.md` | Sonnet | 7 | 7 | 0 |
| `stage_05c_python_infra.md` | Sonnet | 4 | 4 | 0 |
| `stage_05d_python_objects.md` | Sonnet | 5 | 5 | 0 |
| `stage_06a_signature_inventory.md` | Sonnet | 2 | 0 | 2 |
| `stage_06b_behaviour_tests.md` | Sonnet | 8 | 5 | 3 |
| `stage_06c_static_plot_tests.md` | Sonnet | 3 | 2 | 1 |
| `stage_06d_competition_canvas_tests.md` | Sonnet | 10 | 8 | 2 |
| `stage_07a_static_plot_bindings.md` | Sonnet | 5 | 4 | 1 |
| `stage_07b_competition_surface_bindings.md` | Sonnet | 3 | 3 | 0 |
| `stage_07c_static_js.md` | Sonnet | 2 | 2 | 0 |
| `stage_07d_competition_js.md` | Sonnet | 3 | 3 | 0 |
| `stage_08_app_website.md` | Sonnet | 6 | 3 | 3 |
| `stage_09a_docs_status.md` | Sonnet | 3 | 0 | 3 |
| `stage_09b_build_scripts.md` | Sonnet | 1 | 0 | 1 |
| `stage_09c_docs_design.md` | Sonnet | 1 | 0 | 1 |
| `stage_09d_demos_generated.md` | Sonnet | 8 | 2 | 6 |

## Findings whose verdict is not a plain confirmation

| ID | Rated | After | Verdict | Checked by | One line |
|---|---|---|---|---|---|
| S02a-001 | P0 | none | FIXED | own run | Commit 01f5aba returns a circle of radius r/w; weights (2,2), (0.5,0.5), (3,3) put IC vertices exactly on the curve in C++ and Python. |
| S02b-001 | P0 | none | FIXED | own run | Fixed in 01f5aba: equal weights (2,2), (0.5,0.5), (3,3), (1.7,1.7), (4,4) now give the correct unit circle for winset and indifference curve. |
| S02b-003 | P0 | none | FIXED | own run | Fixed in 01f5aba: zero, negative and subnormal weights now raise an end-user error in C++, the C API and Python; no crash. |
| S02c-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Function is the Condorcet winner test, documented that way in every layer; only the name and 'stronger' wording mislead. Q28 open. |
| S02d-006 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Core accepts a null StreamManager and silently drops jitter (C++ and Python), but Q7's decided C API change removes every user path, leaving a P2 core gap. |
| S03a-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Each failing factory call leaks 880 bytes (3000 leaks, 264000 bytes over 300 calls), and a control run leaks nothing; a small error-path leak, so P2 like S03b-007. |
| S04b-001 | P1 | P3 | PARTLY | own run | Test asserts both directions true, but with explicit threshold 0.5, which Q6 treats as 'at least'; the fix would not break it. The default bug is real but untested here. |
| S04b-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No near-quota weighted test; weights 1/1/2.004 still put the losing-coalition point in the winset. Test gap is P2, tests listed under Q6. |
| S04b-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Voronoi tests miss vertex-hitting bisectors; reproduced empty cells (area 4 of 16, 0 of 9). Test gap is P2. |
| S04b-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No near-Plott test; delta 0.03, 0.01, 0.003 all report empty winset and a core found. Test gap is P2, tests listed under Q5. |
| S04d-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Tests match the code and its header comment; they differ from the textbook meaning only. What to change waits on open Q28. |
| S04d-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Tests only use profiles where wins-only and wins-minus-losses agree; real gap, but the right definition is open Q27. |
| S04d-007 | P1 | P2 | DECIDED | own run | Swapping x and y draws leaves 5 test programs green; Q4 Implies already lists profile_generators and golden-value tests. |
| S04d-012 | P1 | P2 | DECIDED | own run | Jitter without a StreamManager is silently accepted; Q7's test list names the missing-StreamManager error. Core-engine placement is not explicitly listed. |
| S04e-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No overflow-count test exists; hull, Voronoi size and pairwise calls with overflowing counts each exit 139. Test gap only; the bugs are S03a-004, S03a-005, SCP-003. |
| S04e-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No test passes core-rejected input to a winset factory; three k=99 calls leak 2,640 bytes under leaks. CI has no leak check. |
| S04e-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No test passes an unknown enum; loss_type=99 returns rc 0 and u=-4. |
| S04e-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No competition or 1D-winset test uses NaN or Inf; a NaN voter gives rc 0, [1,3]. The run_experiment half was checked by reading only. |
| S04e-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No test gives to_polygon a bad vertex count or strategy_kinds a short or null buffer; n_vertices=6 returns rc 0. Null-buffer crash verified by reading only. |
| S04e-006 | P1 | P2 | DECIDED | own run | Tests use threshold 0.5 on odd counts; exact half makes both directions win. Q6 Implies already lists the needed tests; only the ignored return codes are new. |
| S04f-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Unregistered stream name aborts the process (signal 6); no test uses a real manager. Missing test is P2 by the rubric. |
| S04f-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Duplicate alternatives give idx [0,0]; the only tests have one result at index 0. |
| S04f-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Out-of-range indices return OK; both predicate tests are identical in effect. The cycle profile separates them (cc=1, mc=0). |
| S04f-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No zero, negative or huge count tests. Probes: segfault, message 'vector', found=1 with zero voters, live handle for n_alts=0. |
| S04f-006 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No scale test. Yolk returns NaN centre with rc=0 at scale 1e4. |
| S04f-007 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Seeded generator tests check dims, range and finiteness only. No same-seed or golden-value test. Mutation not built. |
| S05a-003 | P0 | P1 | CONFIRMED_SEVERITY_CHANGED | own run | n_alts=30000 crashes, n_alts=50 reads stray memory, but only when the user passes a wrong n_alts. |
| S05a-010 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Segfault, filler rows and Inf/NaN reproduced, but only with a hand-edited list; the root cause is S03a-003. |
| S06a-001 | P1 | P1 | PARTLY | own run | Defaults differ as stated, but the named failing call is wrong; it fails in Python by keyword call without weight, and the positional three-argument call works in both. |
| S06a-002 | P1 | P1 | PARTLY | own run | Order of threshold, dist_config and veto_ideals differs, but the example call cannot be written the same in both languages (status_quo is a vector in R, x and y in Python). |
| S06b-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Gap is real (R crash 139, seed -1 accepted in R) but a missing test is P2; some malformed-input tests do exist. |
| S06b-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Weighted functions only type-checked; R never calls two; C++ tests cover the logic underneath, so a P2 test gap. |
| S06b-006 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | No R or Python test uses Aggregator, Predator or other options; C++ engine tests do, so binding test gap is P2. |
| S06c-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Radius times 1.5 in layer_ic leaves all 64 Python plot tests passing. It is a test gap, not a code bug, so P2. The other breaks and R were not re-run. |
| S06d-004 | P1 | none | DECIDED | reading only | Euclidean stDist and missing payload stats, with the tests, are listed under Q13 Implies. |
| S06d-006 | P1 | P2 | PARTLY | own run | False-empty numbers reproduce but are decided under Q5; the new defect is only the missing empty-winset test. |
| S07a-004 | P1 | P1 | PARTLY | own run | Closing script tag in title, voter name or dim name adds a script (parse5 shows 5 scripts, not 4). The website does not use these builders, so the website claim fails. |
| S08-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Timings reproduced (70 voters 8.3 s); a sync function runs on the event loop by reading shiny. P1 only if Q49 (unanswered) is hosted or invited use. |
| S08-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | A 24 MB body with 2 MB names was accepted; 8 largest runs at once peaked at 2.36 GB; docs are on. P1 only if Q49 is hosted or invited use. |
| S08-006 | P1 | P2 | DECIDED | own run | Winset empty False reproduced for diagonal voters, True on the axes. Q5 already makes scs_winset_is_empty exact, which fixes the label. Only the invisible sliver is new. |
| S09a-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | README names minimax, monotonicity, strategy-proofness; the search found none in the code. Documentation error; depends on open question Q54. |
| S09a-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | README line 25 raises TypeError when run; the four-scalar call works. Documentation error. |
| S09a-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | README line 29 raises AttributeError when run; ws.is_empty() works. Documentation error. |
| S09b-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Lines 58-59 of pre-push.sh delete untracked and revert unstaged files in r/docs and docs/site (own scratch repo); only generated output is normally there, mkdocs already cleans docs/site. |
| S09c-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Helpers compute_centroid, compute_yolk, compute_pareto_set do not exist; Python rejects yolk key. Real, but only in a design document, so P2. |
| S09d-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Lines 11-12 of devScript_MAIN.R are live code; harm is modified tracked files in a developer script. |
| S09d-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Default Python loss prints -4.0 and -25.0 under a linear label; a wrong label in a demo. |
| S09d-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | The unnamed .75 binds to mean; stored hi is 1; demo voters come from the wrong range. |
| S09d-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Load demo needs a 2D file the R save demo no longer writes; one demo script is affected. |
| S09d-007 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Vignette comment says NULL; C code returns NA; one wrong word in an unbuilt file. |
| S09d-008 | P1 | P3 | PARTLY | own run | load_all("r/") resolves to the package on the case-insensitive Mac; it fails only on case-sensitive disks. |

## All findings

"Same cause" lists the findings in other reports that the checker judged to have the same root cause; Stage 11 uses it to merge.

| ID | Rated | After | Verdict | Checked by | One line | Same cause |
|---|---|---|---|---|---|---|
| S02a-001 | P0 | none | FIXED | own run | Commit 01f5aba returns a circle of radius r/w; weights (2,2), (0.5,0.5), (3,3) put IC vertices exactly on the curve in C++ and Python. | S02b-001 |
| S02a-002 | P1 | P1 | CONFIRMED | own run | combine_seed XORs master and run index before mixing; masters 1 and 2 with 100 runs share all 100 seeds and give the same draws. | S04a-002 |
| S02a-003 | P1 | P1 | CONFIRMED | own run | level_set_2d returns a Chebyshev square for Minkowski p of 100 or more, against Q2; the branch is now shared with the winset. | S04a-003, S04b-007 |
| S02a-004 | P1 | P1 | CONFIRMED | own run | Gaussian IC through a point at distance 6.2 or more throws in 2D and returns empty in 1D, in C++, C API, Python and R. | S04a-004 |
| S02a-005 | P1 | P1 | CONFIRMED | own run | level_set_1d swallows config errors; negative sensitivity gives SCS_OK with 0 points via C API, Python and R while 2D throws. | S03a-002, S04a-005 |
| S02b-001 | P0 | none | FIXED | own run | Fixed in 01f5aba: equal weights (2,2), (0.5,0.5), (3,3), (1.7,1.7), (4,4) now give the correct unit circle for winset and indifference curve. | S02a-001 (same root cause, same fix); effects in S04b-002, S04f, S06b, S06c rows |
| S02b-002 | P0 | P0 | CONFIRMED | own run | yolk_2d returns the centroid every time; triangle (0,0),(4,0),(0,3) gives r=1.333 at (1.333,1), but the true Yolk is the incircle, r=1 at (1,1). | S04c-001, S04f-001 (effects); S03b-004 related, separate cause |
| S02b-003 | P0 | none | FIXED | own run | Fixed in 01f5aba: zero, negative and subnormal weights now raise an end-user error in C++, the C API and Python; no crash. | Q18 decision; copilot_findings.md crash class note; S06d table row |
| S02b-004 | P1 | P1 | CONFIRMED | own run | Clipping adds a vertex twice when a bisector hits it, and the cell is dropped; a 2x2 grid of sites returns 3 of 4 cells empty, also through the C API. | S04b-003, S06d-005 (effects) |
| S02b-005 | P1 | P1 | CONFIRMED | own run | Only one median band edge is used, so mirrored voters give a different radius (0.865 vs 0.832); the correct definition is still open in Q22. | S04c-002 (effect) |
| S02b-006 | P1 | P1 | CONFIRMED | own run | With weights {1,1} exactly half wins in both directions in Python and R; proportional weights {0.3,0.1,0.2} and {3,1,2} disagree because of rounding. | S04b-001 (effect); S06b probe x_q6_wmaj_half; S05c-001 separate cause |
| S02c-001 | P1 | P1 | CONFIRMED | own run | Double remainders break exact ties: votes {0,7,35} with 9 seats give (0,2,7), exact rule gives (0,1,8); all 10,731 grid mismatches are exact ties. | S04d-004 |
| S02c-002 | P1 | P1 | CONFIRMED | own run | pairwise_ranking counts wins only with margin > 0 and wrongly claims to delegate; it differs from copeland_scores in 874 of 2000 even-voter cases. Q27 open. | S04d-005 |
| S02c-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Function is the Condorcet winner test, documented that way in every layer; only the name and 'stronger' wording mislead. Q28 open. | S04d-003 |
| S02c-004 | P1 | P1 | CONFIRMED | own run | Out-of-range index returns true in C++ and Python (3, 5, 99, -1 all True); R stops with a range error, so the bindings differ. | S03b-006, S04d-006, S04f-004 |
| S02d-001 | P1 | P1 | CONFIRMED | own run | A zero-vote Aggregator walks toward (0,...,0) in 1D and 2D from both sides, even when the data are shifted by +100; L&S keep it in place. | S04d-008 |
| S02d-002 | P1 | P1 | CONFIRMED | own run | Share-delta step gives zero displacement after 30 rounds in C++ and 20 from Python; it moves only if prior metrics are seeded, which no public entry allows. Q32 open. | S04d-009 |
| S02d-003 | P1 | P1 | CONFIRMED | own run | Reflect never returns for step 1e17 or inf, in C++ and from Python; step 1e9 takes about 1.6 s per move. | S03c-002, S04d-010 |
| S02d-004 | P1 | P1 | CONFIRMED | own run | 500.0001 and 500.0004 give equal signatures, -0 and +0 differ; a run at 3000 with step 1e-3 stops after round 0 as kCycleDetected. | S04d-011 |
| S02d-005 | P1 | P1 | CONFIRMED | reading only | normal_distribution at initialization.h:72 and uniform_real at :89 lie outside Q4's listed lines; only the 2D heading draw is reachable from the C API. | S04d-007 |
| S02d-006 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Core accepts a null StreamManager and silently drops jitter (C++ and Python), but Q7's decided C API change removes every user path, leaving a P2 core gap. | S04d-012, S06d-016, S05a-015 |
| S03a-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Each failing factory call leaks 880 bytes (3000 leaks, 264000 bytes over 300 calls), and a control run leaks nothing; a small error-path leak, so P2 like S03b-007. | S03b-007 (same pattern, profile handles); effects S04e-002, S04f-014 |
| S03a-002 | P1 | P1 | CONFIRMED | own run | Loss type 99 gives quadratic results and distance type 77 gives a Euclidean circle, both SCS_OK; distance and winset functions reject the same value. | S03c-003, S03h-002; tests S04e-003, S04f-012 |
| S03a-003 | P1 | P1 | CONFIRMED | own run | n_vertices 6 returns two uninitialised vertices (ASan fill pattern) with SCS_OK; -1 gives rc 2 'vector'; bad exponent_p gives zero, inf or nan vertices. | S05a-010, S05b-005, S05c-009, S04e-005 |
| S03a-004 | P1 | P1 | CONFIRMED | own run | n_alts 46341 with out_len 1 passes the size check: UBSan overflow at line 1246, rc 1 from the NaN check instead of 3. Out-of-bounds write not run. | SCP-003 (cause), S03a-005, S03a-009, S03c-004, S04e-001 |
| S03a-005 | P1 | P1 | CONFIRMED | own run | n_points -1073741825 wraps the scan length; ASan reports a heap-buffer-overflow read in validate_finite_doubles called from line 1129. | SCP-003 (cause), S03a-004, S03a-009, S03c-004, S04e-001 |
| S03a-006 | P1 | P1 | CONFIRMED | own run | One NaN voter is ignored; many NaN voters or a NaN or Inf seat return NaN/NaN, the same as a real empty winset, all SCS_OK; both canvases reach it. | S05b-009 (R effect), S04e-004 |
| S03b-001 | P0 | P0 | CONFIRMED | own run | All seven tie-break entry points abort the process on an unregistered stream name, from C, Python and R, even with no tie. | S04f-002 (missing test, effect) |
| S03b-002 | P1 | P1 | CONFIRMED | own run | A count of -1073741825 overflows n*2; ASan shows the validator reading past the buffer at lines 2157, 2244, 2281. | SCP-003 (cause pattern), S03a-004, S03a-005, S03a-009, S03c-004, S04e-001, S04f-005 |
| S03b-003 | P1 | P1 | CONFIRMED | own run | Two alternatives at one point give [0, 0] in Python and 1 1 in R; the pairwise matrix shows both are uncovered. | S04f-003 (missing test, effect) |
| S03b-004 | P1 | P1 | CONFIRMED | own run | With my voters the Yolk is NaN with SCS_OK from 2e7 or 3e7; core_2d then raises a misleading not-finite error. | S02b-002 (same step rule, cause) |
| S03b-005 | P1 | P1 | CONFIRMED | reading only | Both draws are arguments of one emplace_back call, whose evaluation order is unspecified; no second compiler was available to observe it. | SCP-004 (same cause in core), S04d-007, S04f-007 |
| S03b-006 | P1 | P1 | CONFIRMED | own run | Out-of-range indices return SCS_OK; the majority predicate returns 1 for them even on a cycle; Python accepts them, R rejects them. | S02c-004 (cause), S04d-006, S04f-004 |
| S03c-001 | P1 | P1 | CONFIRMED | own run | Experiment skips finiteness checks; NaN position with 0 rounds returns OK with NaN result from C and Python; with rounds the core gives an unrelated message. | S04e-004 (effect) |
| S03c-002 | P1 | P1 | CONFIRMED | own run | Inf and 1e17 reflect steps hang, also from Python and a valid website request; NaN jitter and epsilon silently change behaviour. | S02d-003, S02d-010 (cause); S04d-010, S04d-017, S04e-004 (effects) |
| S03c-003 | P1 | P1 | CONFIRMED | own run | Seat rule, boundary and objective 99 run silently as the first enumerator; 99 seat rule runs plurality where Hare was meant. | S03a-002 (same pattern, other enums) |
| S03c-004 | P1 | P1 | CONFIRMED | own run | Count 1073741825 with n_dims 2 wraps, skips validation and segfaults in run and experiment, for competitors and voters. | SCP-003, S03a-004, S03a-009 (same pattern); S04e-001 (effect) |
| S03c-005 | P1 | P1 | CONFIRMED | own run | Null buffer segfaults; short buffer returns 1 (INVALID_ARGUMENT) where sibling accessors return 3; enum order correct today. | S04e-005 (effect) |
| S03h-001 | P1 | P1 | CONFIRMED | own run | Two equal-weight voters, default threshold 0.5: A beats B and B beats A in the C API, Python and R; the unweighted simple-majority function gives false both ways. | S02b-006 (root cause); S04b-001, S04c-010, S04e-006 (effects in tests) |
| SCP-003 | P1 | P1 | CONFIRMED | own run | n_sites -1073741825 crashes the Voronoi C API (exit 139, ASan read in validate_finite_doubles); n_sites -1 gets a clean error. | S03b-002, S03a-009 |
| SCP-004 | P1 | P1 | CONFIRMED | own run | Clang draws x first; the reverse order changes 12 of 25 rankings for one seed. GCC order not observed; Q4 PRNG change alone would not fix it. | S03b-005 |
| S04a-001 | P1 | P1 | CONFIRMED | own run | Q2 fix mutant makes MinkowskiP100LargeCoordsNoOverflow fail (100.6956 vs 100); the boundary test still passes. |   |
| S04a-002 | P1 | P1 | CONFIRMED | own run | combine_seed ignoring the master seed still passes all 43 test_prng tests. |   |
| S04a-003 | P1 | P1 | CONFIRMED | own run | Deleting the p>=100 square branch leaves all 14 level-set tests passing. |   |
| S04a-004 | P1 | P1 | CONFIRMED | own run | Gaussian and Threshold inversion returning 0 leaves all 14 tests passing; no C API test uses those losses. |   |
| S04a-005 | P1 | P1 | CONFIRMED | own run | Upfront config validation in level_set_1d breaks no test; plain rethrow would break the valid unreachable test. |   |
| S04b-001 | P1 | P3 | PARTLY | own run | Test asserts both directions true, but with explicit threshold 0.5, which Q6 treats as 'at least'; the fix would not break it. The default bug is real but untested here. |   |
| S04b-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No near-quota weighted test; weights 1/1/2.004 still put the losing-coalition point in the winset. Test gap is P2, tests listed under Q6. |   |
| S04b-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Voronoi tests miss vertex-hitting bisectors; reproduced empty cells (area 4 of 16, 0 of 9). Test gap is P2. |   |
| S04b-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No near-Plott test; delta 0.03, 0.01, 0.003 all report empty winset and a core found. Test gap is P2, tests listed under Q5. |   |
| S04c-001 | P1 | P1 | CONFIRMED | own run | Mutant with solver step zero passes test_yolk 32/32, integration 32/32, uncovered_set 16/16; real code gives r=1.3333 where incircle gives r=1. | S02b-002 (cause) |
| S04c-002 | P1 | P1 | CONFIRMED | own run | No value or invariance test for even n or supermajority; reflection changes radius by up to 0.05 for n=6 and 8, zero for n=5. | S02b-005 (cause) |
| S04d-001 | P1 | P1 | CONFIRMED | own run | Mutating ties to highest index fails only this test; voter at 1.0 is an exact tie. Only the voter tie is Q7; seat and leader ties are not. |   |
| S04d-002 | P1 | P1 | CONFIRMED | own run | Picking the last maximum in leader_index fails only the Predator test; the two parties tie at 0.6. |   |
| S04d-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Tests match the code and its header comment; they differ from the textbook meaning only. What to change waits on open Q28. |   |
| S04d-004 | P1 | P1 | CONFIRMED | own run | Hare gives (0,2,7) for {0,7,35} with 9 seats, exact answer (0,1,8); second case (10,61,89) vs (9,61,90). Existing tests pass. |   |
| S04d-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Tests only use profiles where wins-only and wins-minus-losses agree; real gap, but the right definition is open Q27. |   |
| S04d-006 | P1 | P1 | CONFIRMED | own run | Indices 99, -1, 3 do not throw in either predicate; no test in the slice tries them. |   |
| S04d-007 | P1 | P2 | DECIDED | own run | Swapping x and y draws leaves 5 test programs green; Q4 Implies already lists profile_generators and golden-value tests. |   |
| S04d-008 | P1 | P1 | CONFIRMED | own run | Aggregator with no supporters heads to the origin (8 to 7 in one round); no test covers it. |   |
| S04d-009 | P1 | P1 | CONFIRMED | own run | 50-round run with share-delta policy leaves a Hunter at -3; no engine test uses the policy. Reviewer rated it plausible; I ran it. |   |
| S04d-010 | P1 | P1 | CONFIRMED | own run | Broken lower-bound reflection leaves all tests green; a step of 1e17 hangs (timeout after 5 s). |   |
| S04d-011 | P1 | P1 | CONFIRMED | own run | Signatures of 1234.5671 and 1234.5674 are identical at resolution 1e-9; cycle test uses a stationary state. The P1 part is the precision loss. |   |
| S04d-012 | P1 | P2 | DECIDED | own run | Jitter without a StreamManager is silently accepted; Q7's test list names the missing-StreamManager error. Core-engine placement is not explicitly listed. |   |
| S04e-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No overflow-count test exists; hull, Voronoi size and pairwise calls with overflowing counts each exit 139. Test gap only; the bugs are S03a-004, S03a-005, SCP-003. |   |
| S04e-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No test passes core-rejected input to a winset factory; three k=99 calls leak 2,640 bytes under leaks. CI has no leak check. |   |
| S04e-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No test passes an unknown enum; loss_type=99 returns rc 0 and u=-4. |   |
| S04e-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No competition or 1D-winset test uses NaN or Inf; a NaN voter gives rc 0, [1,3]. The run_experiment half was checked by reading only. |   |
| S04e-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No test gives to_polygon a bad vertex count or strategy_kinds a short or null buffer; n_vertices=6 returns rc 0. Null-buffer crash verified by reading only. |   |
| S04e-006 | P1 | P2 | DECIDED | own run | Tests use threshold 0.5 on odd counts; exact half makes both directions win. Q6 Implies already lists the needed tests; only the ignored return codes are new. |   |
| S04f-001 | P1 | P1 | CONFIRMED | own run | Both Yolk tests use symmetric inputs. Library gives r=3.18 on an asymmetric profile; my own search gives 2.594. Existing tests pass. |   |
| S04f-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Unregistered stream name aborts the process (signal 6); no test uses a real manager. Missing test is P2 by the rubric. |   |
| S04f-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Duplicate alternatives give idx [0,0]; the only tests have one result at index 0. |   |
| S04f-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Out-of-range indices return OK; both predicate tests are identical in effect. The cycle profile separates them (cc=1, mc=0). |   |
| S04f-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No zero, negative or huge count tests. Probes: segfault, message 'vector', found=1 with zero voters, live handle for n_alts=0. |   |
| S04f-006 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | No scale test. Yolk returns NaN centre with rc=0 at scale 1e4. |   |
| S04f-007 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Seeded generator tests check dims, range and finiteness only. No same-seed or golden-value test. Mutation not built. |   |
| S05a-001 | P0 | P0 | CONFIRMED | own run | Matrix input gives rankings (2,1) for all three voters; flat row-major data gives (1,2) for voter 2. |   |
| S05a-002 | P0 | P0 | CONFIRMED | own run | NULL or numeric(0) in dist or loss config exits with code 139 in all three cases run. |   |
| S05a-003 | P0 | P1 | CONFIRMED_SEVERITY_CHANGED | own run | n_alts=30000 crashes, n_alts=50 reads stray memory, but only when the user passes a wrong n_alts. |   |
| S05a-004 | P1 | P1 | CONFIRMED | own run | Short weights and short positions are accepted silently; distance returns 3 and competition builds 3 competitors from 2 numbers. |   |
| S05a-005 | P1 | P1 | CONFIRMED | own run | Default dist_config gives n_dims 1 for 2D data without an error; n_dims=2L gives 2. |   |
| S05a-006 | P1 | P1 | CONFIRMED | own run | Seeds 0, -1 and NaN give one stream; Inf, 1e30 and 2^64 give another; Python rejects them. |   |
| S05a-007 | P1 | P1 | CONFIRMED | own run | uniform_choice(3e9) returns a negative number where Python returns 2681553520; 2.7 is truncated. |   |
| S05a-008 | P1 | P1 | CONFIRMED | own run | distance_to_utility(2) is -2 in R (linear default) and -4 in Python (quadratic default). |   |
| S05a-009 | P1 | P1 | CONFIRMED | reading only | Name and shape differences are real in the items I looked at; I did not re-run the full 30-plus list, which Stage 6 owns. |   |
| S05a-010 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Segfault, filler rows and Inf/NaN reproduced, but only with a hand-edited list; the root cause is S03a-003. |   |
| S05b-001 | P0 | P0 | CONFIRMED | own run | Three empty or NULL config elements each killed R with exit 139. |   |
| S05b-002 | P0 | P0 | CONFIRMED | reading only | Unguarded integer division at competition.c:146. arm64 gives a clean error; the x86-64 crash is by logic and was not run. |   |
| S05b-003 | P0 | P0 | CONFIRMED | own run | Short vectors are read past the end and give wrong values with no error: distance 3 and 5, a wrong weighted majority, a profile built from 5 of 6 values. |   |
| S05b-004 | P0 | P0 | CONFIRMED | own run | Empty headings gave exit 139; a short positions vector gave garbage start positions with no error. |   |
| S05b-005 | P1 | P1 | CONFIRMED | own run | A hand-built level set with 6 of 7 elements was accepted and returned a polygon; the other cases were not re-run. |   |
| S05b-006 | P1 | P1 | CONFIRMED | own run | Seeds -1 and NaN give the same stream as seed 0; Inf, 2^64 and 1e30 give one identical stream. This conflicts with Q4. |   |
| S05b-007 | P1 | P1 | CONFIRMED | own run | uniform_choice(3e9) returned values from -2146653155 to 2147427156. |   |
| S05c-001 | P0 | P0 | CONFIRMED | own run | Short weights array is read past its end: wrong answers for lengths 4 and 2, exit 138 with a guard page behind a one-element array. |   |
| S05c-002 | P1 | P1 | CONFIRMED | own run | distance_to_utility(2) is -4 in Python and -2 in R; R threshold default is 0. Open question Q62 is unanswered. |   |
| S05c-003 | P1 | P1 | CONFIRMED | own run | Same positional call (v, cfg, 3) gives 6x2 in Python (k=3) and 1x2 in R (grid 3). |   |
| S05c-004 | P1 | P1 | CONFIRMED | own run | square_four status_quo is None in Python and not NULL in R (is.null FALSE); only that scenario was run. |   |
| S05d-001 | P0 | P0 | CONFIRMED | own run | A one-element weights view with 5 voters gave 'weight[1] = -1.0', a value the caller never passed, so the C code reads past the buffer. |   |
| S05d-002 | P1 | P1 | CONFIRMED | own run | A destroyed StreamManager passed to competition_run gives a trace identical to the no-manager, zero-jitter run, with no error. |   |
| S05d-003 | P1 | P1 | CONFIRMED | own run | Odd-length, 3-column and transposed arrays are accepted by profile_build_spatial and give wrong profiles with no error. R matrix case not rerun. |   |
| S05d-004 | P1 | P1 | CONFIRMED | own run | draw_voters returns a flat array that competition_run rejects with 'Flat position arrays require an explicit n_dims', against its own docstring. |   |
| S05d-005 | P1 | P1 | CONFIRMED | reading only | Printed R and Python signatures differ in names, order and defaults for weighted_winset_2d, winset_2d, profile_uniform_spatial and profile_build_spatial; no owner decision allows it. |   |
| S06a-001 | P1 | P1 | PARTLY | own run | Defaults differ as stated, but the named failing call is wrong; it fails in Python by keyword call without weight, and the positional three-argument call works in both. |   |
| S06a-002 | P1 | P1 | PARTLY | own run | Order of threshold, dist_config and veto_ideals differs, but the example call cannot be written the same in both languages (status_quo is a vector in R, x and y in Python). | S05a-009 (cause), S05d-005, S05c-003 |
| S06b-001 | P0 | P0 | CONFIRMED | own run | Ran R experiment: non-moving stickers give different positions per run; the existing test expects the wrong layout and passes. |   |
| S06b-002 | P1 | P1 | CONFIRMED | own run | R default loss is linear (-2), Python quadratic (-4); the tests assert opposite things; owner question Q62 is still open. |   |
| S06b-003 | P1 | P1 | CONFIRMED | own run | Matrix input gives wrong rankings and wrong centroid or hull in R; no R test passes a matrix. | S05a-001, S05d-003 |
| S06b-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Gap is real (R crash 139, seed -1 accepted in R) but a missing test is P2; some malformed-input tests do exist. |   |
| S06b-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Weighted functions only type-checked; R never calls two; C++ tests cover the logic underneath, so a P2 test gap. |   |
| S06b-006 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | No R or Python test uses Aggregator, Predator or other options; C++ engine tests do, so binding test gap is P2. |   |
| S06b-007 | P1 | P1 | CONFIRMED | own run | Upper-case strings accepted in Python, rejected in R for distance, loss, tie break and competition strings. |   |
| S06b-008 | P1 | P1 | CONFIRMED | own run | Zero-alternative profile: Python returns empty results, R errors on export and score functions. | S03b-009 |
| S06c-001 | P1 | P1 | CONFIRMED | own run | R widget HTML writes voters_x as 0.3 and level_values as a bare number; node shows forEach fails and the voter loop runs zero times. |   |
| S06c-002 | P1 | P1 | CONFIRMED | own run | Re-ran four table rows in both languages; the differences match (unknown layer type, negative n, title None, empty voters). Low impact, P1 by the Stage 6 rule. |   |
| S06c-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Radius times 1.5 in layer_ic leaves all 64 Python plot tests passing. It is a test gap, not a code bug, so P2. The other breaks and R were not re-run. |   |
| S06d-001 | P1 | P1 | CONFIRMED | reading only | All fixtures use two stickers, one seat, 1 or 2 rounds, fixed step, no StreamManager, so frames are identical. |   |
| S06d-002 | P1 | P1 | CONFIRMED | own run | Five injected faults (frames, shares, voters swapped, winset k, axis limits) pass all 42 Python tests; voter swap also passes all R tests. I did not rerun all 16. |   |
| S06d-003 | P1 | P1 | CONFIRMED | own run | Removing the trace-metric default for IC or winset passes all 42 tests yet changes the Manhattan payload. |   |
| S06d-004 | P1 | none | DECIDED | reading only | Euclidean stDist and missing payload stats, with the tests, are listed under Q13 Implies. |   |
| S06d-005 | P1 | P1 | CONFIRMED | own run | Three or four sites give one Voronoi cell on the canvas; the two-site fixture cannot show it; co-located case gives zero votes. |   |
| S06d-006 | P1 | P2 | PARTLY | own run | False-empty numbers reproduce but are decided under Q5; the new defect is only the missing empty-winset test. |   |
| S06d-007 | P1 | P1 | CONFIRMED | own run | Python file with bare NaN for an empty 1D winset fails to load in R with a JSON lexical error. |   |
| S06d-008 | P1 | P1 | CONFIRMED | own run | Default-size R widget saves width {} and the reloaded widget fails to render; explicit size works. |   |
| S06d-009 | P1 | P1 | CONFIRMED | own run | Odd-length and matrix voters accepted without error and read differently in R and Python; report's 3x3 numbers depend on matrix contents. |   |
| S06d-010 | P1 | P1 | CONFIRMED | own run | max_rounds 0 gives R labels 'Round ', 'Final' for one frame; Python gives 'Final'. |   |
| S07a-001 | P1 | P1 | CONFIRMED | own run | R serialises one voter as a bare number ("voters_x":0.3); the JavaScript loop on .length never runs, so the voter is not drawn. |   |
| S07a-002 | P1 | P1 | CONFIRMED | own run | Python layer_ic and layer_centroid both return the base dict; both results carry all layers. |   |
| S07a-003 | P1 | P1 | CONFIRMED | own run | R reads an n x 2 matrix column-wise giving wrong voters (0 2 4 / 1 3 5); Python reads rows correctly. No error in R. |   |
| S07a-004 | P1 | P1 | PARTLY | own run | Closing script tag in title, voter name or dim name adds a script (parse5 shows 5 scripts, not 4). The website does not use these builders, so the website claim fails. |   |
| S07a-005 | P1 | P1 | CONFIRMED | own run | NaN voter: Python xlim is [nan, nan]; R xlim is [-0.5, 1.5] and the voter is sent as null, drawn at x = 0. |   |
| S07b-001 | P1 | P1 | CONFIRMED | own run | My own vote count at the final positions gives 0.495 for competitor 1; the Final frame shows 0.446, the same as round 3. Rounds 1 to 3 match my count. |   |
| S07b-002 | P1 | P1 | CONFIRMED | own run | Script-element count rises from 4 to 5 or 6 (competition page) and 7 (surface page) with a name, title or label containing the break-out text. R escapes it. |   |
| S07b-003 | P1 | P1 | CONFIRMED | own run | The guard has no voter term. Time grows about n^3 (0.16 s, 0.91 s, 6.67 s for 11, 21, 41 voters). The C export rebuilds the winset on each call. |   |
| S07c-001 | P1 | P1 | CONFIRMED | reading only | project() uses w and h copied once at line 569; resize() at line 604 never updates them, so labels stay placed for the old size. |   |
| S07c-002 | P1 | P1 | CONFIRMED | own run | R run shows one voter or alternative is sent as a bare value; the widget loops on .length and draws nothing or one letter. The surface throws only when n_levels is 1. |   |
| S07d-001 | P1 | P1 | CONFIRMED | own run | The Area panel sums per-holder winsets: it shows 7.2931 where my Monte Carlo union gives 3.42. Same in R and Python. Q35 is unanswered, so the fix is an owner choice. |   |
| S07d-002 | P1 | P1 | CONFIRMED | own run | R's browser JSON has null; the JS shows Length 0.0000 for R and empty for Python. A saved R file holds the string NaN instead, a different failure. |   |
| S07d-004 | P1 | P1 | CONFIRMED | own run | A 3-seat run won by one competitor shows Seats: 1. The count is taken from frame 0 and never updated. Q36 is unanswered. |   |
| S08-001 | P1 | P1 | CONFIRMED | own run | Dockerfile copies no tests/; a mini CMake project with a missing source stops with Generate step failed. The real configure needs network and was not run. |   |
| S08-002 | P1 | P1 | CONFIRMED | own run | A request with 6000 voters returns 422 with a list detail; node shows new Error(list).message is [object Object]. |   |
| S08-003 | P1 | P1 | CONFIRMED | own run | 0.56 with 25 voters gives k=15 (exact is 14) through the service; the winset bounds differ. 13 of 9,950 pairs are wrong, all with 25 or more voters. |   |
| S08-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Timings reproduced (70 voters 8.3 s); a sync function runs on the event loop by reading shiny. P1 only if Q49 (unanswered) is hosted or invited use. |   |
| S08-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | A 24 MB body with 2 MB names was accepted; 8 largest runs at once peaked at 2.36 GB; docs are on. P1 only if Q49 is hosted or invited use. |   |
| S08-006 | P1 | P2 | DECIDED | own run | Winset empty False reproduced for diagonal voters, True on the axes. Q5 already makes scs_winset_is_empty exact, which fixes the label. Only the invisible sliver is new. |   |
| S09a-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | README names minimax, monotonicity, strategy-proofness; the search found none in the code. Documentation error; depends on open question Q54. |   |
| S09a-002 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | README line 25 raises TypeError when run; the four-scalar call works. Documentation error. |   |
| S09a-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | README line 29 raises AttributeError when run; ws.is_empty() works. Documentation error. |   |
| S09b-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Lines 58-59 of pre-push.sh delete untracked and revert unstaged files in r/docs and docs/site (own scratch repo); only generated output is normally there, mkdocs already cleans docs/site. |   |
| S09c-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Helpers compute_centroid, compute_yolk, compute_pareto_set do not exist; Python rejects yolk key. Real, but only in a design document, so P2. |   |
| S09d-001 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Lines 11-12 of devScript_MAIN.R are live code; harm is modified tracked files in a developer script. |   |
| S09d-002 | P1 | P1 | CONFIRMED | own run | The front-page Python example raises TypeError on alt_xy; winset_2d has no such parameter. |   |
| S09d-003 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | Default Python loss prints -4.0 and -25.0 under a linear label; a wrong label in a demo. |   |
| S09d-004 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | own run | The unnamed .75 binds to mean; stored hi is 1; demo voters come from the wrong range. |   |
| S09d-005 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Load demo needs a 2D file the R save demo no longer writes; one demo script is affected. |   |
| S09d-006 | P1 | P1 | CONFIRMED | own run | R default loss is linear and Python's is quadratic; the same as S05a-008; intended default is open question Q62. |   |
| S09d-007 | P1 | P2 | CONFIRMED_SEVERITY_CHANGED | reading only | Vignette comment says NULL; C code returns NA; one wrong word in an unbuilt file. |   |
| S09d-008 | P1 | P3 | PARTLY | own run | load_all("r/") resolves to the package on the case-insensitive Mac; it fails only on case-sensitive disks. |   |

## What the checkers could not run

- **`stage_02a_core_rng_preference.md`:** The Stage 2 reviewer's scratch scripts were in another session's scratchpad. I did not open them or rerun them, and I compared only against the numbers in the report. I did not check the plot IC layers (plots.py, competition_canvas.R) for S02a-004 at run time. I checked that finding through the public ic_polygon_2d and ic_interval_1d functions only.
- **`stage_02b_geometry.md`:** Nothing was left unchecked. My pattern-search brute-force Yolk solver is not exact, but every case only needed it to find a radius smaller than yolk_2d's, and it did.
- **`stage_02d_competition.md`:** S02d-005: I could not show a libc++ against libstdc++ difference in draws, because no GCC is installed and installs are not allowed. That finding is checked by reading only.
- **`stage_03a_helpers_geometry.md`:** I did not run the out-of-bounds write in S03a-004 with fully finite data, because it needs an 8.6 GB matrix and would run past the five-minute limit. I did not run the n_vertices = 1<<30 overflow case in S03a-003; that case is settled by reading the code. I could not make the std::sort over NaN in S03a-006 over-read under ASan, so that part rests on reading the code. I did not look for an input that makes the boolean winset operations throw.
- **`stage_03b_geometry_aggregation.md`:** S03b-005: I could not observe two compilers disagreeing, because only Apple clang is installed. S03b-002: the scs_draw_voters and scs_profile_export_rankings cases are checked by reading only, because running them needs 16 to 32 GB of memory.
- **`stage_03c_rng_competition.md`:** The UBSan signed-overflow line for S03c-004 was not reproduced. DYLD_LIBRARY_PATH loaded the release libscs_api, so the ASan run showed the out-of-bounds stack read but no source lines. The accessor overflow in S03c-004 was checked by reading only, because it needs more than 2^31 stored values.
- **`copilot_findings.md`:** GCC is not installed here (gcc is Apple clang), so I could not see which order GCC uses for the two draws in SCP-004. The large positive n_sites case in SCP-003 needs a buffer of more than 16 GB, so I checked it by reading only.
- **`stage_06d_competition_canvas_tests.md`:** I did not rerun all 16 injected faults, only 5. I did not recompute the Q13 distance numbers or run the JavaScript player. The R mutation was a single fault (voters swapped).
- **`stage_07a_static_plot_bindings.md`:** I did not re-run the JavaScript with a stand-in DOM for the NaN rendering in S07a-005 or run the R layer functions for S07a-002. I read the JavaScript arithmetic and relied on R copy-on-modify.
