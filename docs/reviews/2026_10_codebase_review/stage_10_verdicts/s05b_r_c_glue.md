# Stage 10 check of stage_05b_r_c_glue.md
Model: Sonnet 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 7

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S05b-001 | P0 | CONFIRMED | P0 | Empty config element kills R (exit 139) in three of three runs. |
| S05b-002 | P0 | CONFIRMED | P0 | Unguarded integer division at competition.c:146; clean error on arm64, SIGFPE on x86-64 by logic. |
| S05b-003 | P0 | CONFIRMED | P0 | Short vectors are read past the end and give wrong numbers with no error. |
| S05b-004 | P0 | CONFIRMED | P0 | Garbage start positions, and exit 139 on empty headings. |
| S05b-005 | P1 | CONFIRMED | P1 | Hand-built level set with 6 of 7 elements is accepted. |
| S05b-006 | P1 | CONFIRMED | P1 | Bad seeds silently map to other seeds; conflicts with Q4. |
| S05b-007 | P1 | CONFIRMED | P1 | uniform_choice(3e9) returns negative numbers. |

Work folder: /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s05b_r_c_glue/ (t.sh, out.txt). Each R run used the quiet crash handler.

### S05b-001 [P0] Config builders read element 0 without checking length
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** r/src/scs_r_helpers.h:47-51 (build_dist_config), :67-71 (build_loss_config); competition.c config builders as cited.
- **How I tried to refute it:** Looked for a guard in make_loss_config and make_dist_config (r/R/utils.R:36-110). They only apply as.double, which keeps length 0. Ran three inputs in separate processes.
- **Independent check:** t.sh, out.txt. `make_loss_config(sensitivity=numeric(0))`, `make_loss_config(threshold=NULL)` and `make_dist_config(order_p=numeric(0))` each used in a call: exit=139 each time.
- **Differences from the report:** none. Reach is a user mistake (NULL for "not set"), so ordinary enough for P0.
- **Duplicates and related:** S05a-002 (R-side, same pattern, per stage_05a line 52); S06b map row.
- **Note for the fix plan:** One checking helper used by all builders, plus checks in the R constructors.

### S05b-002 [P0] competition_run divides by the number of weights
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** r/src/competition.c:146 (and the same line in competition_run_experiment, about :480).
- **How I tried to refute it:** Checked whether R code stops empty weights first: it does not, `make_dist_config(weights=numeric(0))` reached the C API. On arm64 the result is the clean error "n_competitors, n_voters, and n_dims must all be >= 1" (so not reproduced as a crash here). Integer division by zero is undefined in C and traps on x86-64.
- **Independent check:** by reading: `const int n_voters = (int)(XLENGTH(voter_ideals) / dc.n_weights);` with n_weights from the user's vector. Run on arm64 gave the clean error (out.txt, comp0). The x86-64 crash was not run by me.
- **Differences from the report:** none. The crash is platform dependent and not shown in R here.
- **Duplicates and related:** S05a (stage_05a line 295 note).
- **Note for the fix plan:** Check n_weights >= 1 before dividing.

### S05b-003 [P0] Implied lengths never checked
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** functions.c:41, :379-382; winset.c:55-57; profile.c:83-85; social.c:49-55.
- **How I tried to refute it:** Looked for length checks in the glue and in the R wrappers; ran my own inputs.
- **Independent check:** out.txt: `calculate_distance(0,3)` returns 3 (correct would be an error); with weights c(1,1,1) and 2-element points returns 5; `weighted_majority_prefers_2d(..., weights=c(1))` TRUE, with c(1,1,1) FALSE; `profile_from_utility_matrix(c(3,2,1,1,2),2L,3L)` builds a profile from 5 of 6 values with no error. pairwise_ranking_from_matrix not re-run.
- **Differences from the report:** none found.
- **Duplicates and related:** S05d-001 to -003 and S05c-001 for Python (per the report); S06b rows.
- **Note for the fix plan:** One length-check helper in the glue.

### S05b-004 [P0] competition_run position and heading lengths
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** r/src/competition.c:145-154 and the experiment version.
- **How I tried to refute it:** Ran the report's two cases with my own seeds.
- **Independent check:** out.txt: empty headings with two hunters gives exit=139. Three competitors with one position: round 1 positions printed as 0.1, 2.65e-315, 2.59e-314 (heap bytes), no error.
- **Differences from the report:** none.
- **Duplicates and related:** none found beyond the S05b-003 root cause (unchecked implied lengths).
- **Note for the fix plan:** Check position and heading lengths in glue and R.

### S05b-005 [P1] level_set_to_polygon takes a hand-built level set unchecked
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/src/functions.c:168-218.
- **How I tried to refute it:** The function is exported, so hand-built input is reachable.
- **Independent check:** `level_set_to_polygon(list("circle",0,0,1,1,2), 8L)` (6 of 7 elements) returned an 8-row polygon with no error (a read past the list end that happened to give a sane value). Other cases in the report not re-run.
- **Differences from the report:** none.
- **Duplicates and related:** S03a-003 (C API side), S05a-010.
- **Note for the fix plan:** Accept only objects returned by level_set_2d; check list length and types.

### S05b-006 [P1] Seeds converted with an undefined cast
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/src/stream_manager.c:31, :65, :76, :88, :140, :154; competition.c master_seed. Decision: Q4.
- **How I tried to refute it:** Q4 requires the same seed to give the same draws everywhere, so mapping -1 to 0 is not allowed. Ran the seeds.
- **Independent check:** out.txt first draw: seeds 0, -1 and NaN all give 0.2673575; Inf, 2^64 and 1e30 all give 0.4472205. Matches the report. The Python side was not re-run.
- **Differences from the report:** none. Not listed under Q4 "Implies", so it is a new finding.
- **Duplicates and related:** S05a-006.
- **Note for the fix plan:** Validate seeds as finite whole numbers in range, with an error that names the value.

### S05b-007 [P1] uniform_choice wraps to negative
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** r/src/stream_manager.c:157 (`ScalarInteger((int)out)`).
- **How I tried to refute it:** Reach is narrow (n above 2^31) but the documented result is a 0-based index, so a negative value is wrong.
- **Independent check:** out.txt: 3000 draws of `uniform_choice("c", 3e9)` range from -2146653155 to 2147427156.
- **Differences from the report:** none.
- **Duplicates and related:** S05a-007.
- **Note for the fix plan:** Return a double or reject n above INT_MAX.
