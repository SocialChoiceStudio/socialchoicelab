# Stage 10 check of stage_09d_demos_generated.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 8

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S09d-001 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Lines 11-12 of devScript_MAIN.R are live code; harm is modified tracked files in a developer script. |
| S09d-002 | P1 | CONFIRMED | P1 | Front-page Python example raises TypeError on `alt_xy`. |
| S09d-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Python default gives -4.0 and -25.0 under a "linear loss" label; wrong label in a demo. |
| S09d-004 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Unnamed .75 binds to `mean`; sampler has hi = 1. Demo draws a wrong range. |
| S09d-005 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Load demo needs a 2D file the R save demo no longer writes. |
| S09d-006 | P1 | CONFIRMED | P1 | R and Python defaults differ; same as S05a-008 and S05c-002; intended default is open question Q62. |
| S09d-007 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Vignette comment says NULL; function returns NA. One wrong word in an unbuilt file. |
| S09d-008 | P1 | PARTLY | P3 | Step works on the owner's case-insensitive Mac; fails only on case-sensitive disks. |

### S09d-001 [P1] R development script runs document() and install() when sourced
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/devScript_MAIN.R:11-12 (line 10 is the comment); r/README.md:50-57 says to run the file line by line.
- **How I tried to refute it:**
  - Checked whether the lines are comments: they are indented code with no `#`.
  - Checked whether the README makes the run likely: it does, it says to run this file.
  - Rubric table: a rewrite of generated files in a script named devScript, reversible, is not a wrong result, crash or data loss.
- **Independent check:** by reading, lines 10-12 of r/devScript_MAIN.R: "# After any change ... run at the console:" then `   devtools::document()` and `   devtools::install()`. I did not run them (hard constraint).
- **Differences from the report:** none on mechanism; severity is P2.
- **Duplicates and related:** S09d-009, S09d-010 (the changes it makes).
- **Note for the fix plan:** comment out the two lines.

### S09d-002 [P1] Python API quick start calls winset_2d with wrong keywords
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** docs/python/api/index.md:20; signature at python/src/socialchoicelab/_winset.py:268-274 (status_quo_x, status_quo_y, voter_ideals_xy, ...).
- **How I tried to refute it:**
  - Looked for a second `winset_2d` or alias that accepts `alt_xy`: none; the signature has no `**kwargs`.
  - Ran the call.
  - It is the front page of the Python docs, so a first copy-paste fails. That fits a contract break at P1.
- **Independent check:** $S10/work/s09d_demos_generated/t.py with `$PY`. Output: `TypeError winset_2d() got an unexpected keyword argument 'alt_xy'`.
- **Differences from the report:** none.
- **Duplicates and related:** S09a-002, S09a-003 (same kind of fault in other docs).
- **Note for the fix plan:** change the example to `winset_2d(0, 0, voter_ideals)`.

### S09d-003 [P1] Python devScript labels quadratic output as "linear loss"
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** python/devScript_MAIN.py:61-64; default at python/src/socialchoicelab/_types.py:149.
- **How I tried to refute it:**
  - Checked whether Python's default might be linear: it is quadratic.
  - Ran the calls with the default and with an explicit linear config.
  - The default itself is an open question (Q62), but the label is wrong whichever default is chosen. Severity is a wrong label in a demo.
- **Independent check:** t.py. Output: `-4.0 -25.0` with the default; `-2.0` with `make_loss_config("linear")`.
- **Differences from the report:** none.
- **Duplicates and related:** S05a-008, S05c-002, S09d-006 (cause).
- **Note for the fix plan:** fix the label, or pass a linear config, after Q62 is answered.

### S09d-004 [P1] R three-candidate demo gives voters range [-0.75, 1.0]
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/competition_2D_demo_3Cand.R:20; formals at r/R/voter_sampler.R:35-37.
- **How I tried to refute it:**
  - Checked whether `.75` could reach `hi`: formals order is kind, mean, sd, lo, hi, so it binds to `mean`.
  - Ran the sampler constructor and looked at the stored parameters.
  - A demo with a lopsided voter range gives a wrong picture, but no library result is wrong.
- **Independent check:** $S10/work/s09d_demos_generated/t.R. Output: `param1: num -0.75`, `param2: num 1`.
- **Differences from the report:** none.
- **Duplicates and related:** none found.
- **Note for the fix plan:** write `lo = -.75, hi = .75`.

### S09d-005 [P1] R load demo reads a 2D file the R save demo never writes
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/canvas_load_demo.R:20,40-41; r/canvas_save_demo.R:72-125 (commented out, save at :124); r/R/competition_canvas.R:819-821 stops on a missing file.
- **How I tried to refute it:**
  - Looked for another place that writes PATH_2D in the R save demo: only the commented line 124.
  - Checked for the file on disk: the repository `tmp/` holds only `.scscanvas` files, no `.scsview`.
  - Reach is one demo script.
- **Independent check:** by reading the lines above; `load_competition_canvas` begins `if (!file.exists(path)) stop("... file not found ...")`.
- **Differences from the report:** none.
- **Duplicates and related:** S09d-016 and S09d-017 (same demo drift).
- **Note for the fix plan:** skip the 2D load when the file is absent, or restore the 2D save.

### S09d-006 [P1] R and Python loss defaults differ
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/R/utils.R:87,91; python/src/socialchoicelab/_types.py:149,153; r/R/functions.R:66.
- **How I tried to refute it:**
  - Looked for an owner decision that makes the difference intended: none. owner_questions.md Q62 is the open question about it.
  - Read both defaults: R linear with threshold 0, Python quadratic with threshold 1.
  - Ran Python: `distance_to_utility(2.0)` is -4.0. R gives -2 (ran `distance_to_utility(2)` in R).
- **Independent check:** t.py and t.R outputs above.
- **Differences from the report:** none. The intended default is open (Q62), so the fix is not yet decided.
- **Duplicates and related:** S05a-008 states the cause; S05c-002 and S09d-003 are effects.
- **Note for the fix plan:** wait for the Q62 answer.

### S09d-007 [P1] Vignette says NULL; function returns NA
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** r/doc/spatial_voting.Rmd:127; r/src/social.c:123 returns `ScalarInteger(NA_INTEGER)` when not found.
- **How I tried to refute it:**
  - Checked that the C code is the only return path: `found ? winner + 1 : NA_INTEGER`.
  - Checked whether the vignette is built: the finding itself says it is not (S09d-013), so the text is read only.
  - One wrong word in a comment.
- **Independent check:** by reading r/src/social.c:120-123 and the Rmd line 127. I did not run the R call.
- **Differences from the report:** none.
- **Duplicates and related:** none found.
- **Note for the fix plan:** change "NULL" to "NA".

### S09d-008 [P1, plausible] Six R demos fail load_all("r/") from the r/ folder
- **Verdict:** PARTLY
- **Severity after check:** P3
- **Where it is now:** r/canvas_save_demo.R:15, r/canvas_load_demo.R:13 and the four competition demos (header lines 3-7, `load_all("r/")`).
- **How I tried to refute it:**
  - Copied r/ and, from inside the copy, resolved `"r/"`. `normalizePath("r/")` gave `.../r/R`, because the disk ignores letter case.
  - `pkgload::pkg_path("r/")` returned the package folder `.../r`, so `load_all("r/")` finds the package.
  - `file.exists("r/DESCRIPTION")` is FALSE, which shows the path works only by the case match. On a case-sensitive disk it fails.
- **Independent check:** run in $S10/work/s09d_demos_generated/cp/r. Output: `normalizePath` gave `.../cp/r/R`, `pkg_path` gave `.../cp/r`.
- **Differences from the report:** the claim "fails" is wrong on the owner's Mac. It is true on case-sensitive disks.
- **Duplicates and related:** none found.
- **Note for the fix plan:** write `load_all(".")` and say which folder the script expects.
