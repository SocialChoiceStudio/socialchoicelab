# Stage 10 check of stage_03a_helpers_geometry.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 6

The report was written at e6772eb. The code it cites in `src/c_api/scs_api.cpp` is unchanged at cbeb486, and the line numbers still match.

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S03a-001 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | Each failing winset factory call leaks 880 bytes (3000 leaks, 264000 bytes for 300 calls); a small error-path leak, P2 like S03b-007. |
| S03a-002 | P1 | CONFIRMED | P1 | Loss type 99 gives quadratic results and distance type 77 gives a Euclidean circle, both with SCS_OK; distance and winset functions reject the same value. |
| S03a-003 | P1 | CONFIRMED | P1 | n_vertices 6 returns 2 filler vertices with SCS_OK (ASan fill pattern); -1 gives rc 2 "vector"; exponent_p 0, -2, 5000 give zero, inf or nan vertices with SCS_OK. |
| S03a-004 | P1 | CONFIRMED | P1 | n_alts 46341 with out_len 1 passes the buffer check (UBSan overflow at :1246; rc 1 from the later NaN check, not 3). Out-of-bounds write not run. |
| S03a-005 | P1 | CONFIRMED | P1 | n_points -1073741825 wraps the scan length; ASan reports a heap-buffer-overflow read at :127 called from :1129. |
| S03a-006 | P1 | CONFIRMED | P1 | NaN or Inf voters and seats return SCS_OK; one NaN voter is ignored, many NaN voters or a NaN seat give "empty". Reachable from both canvases. |

### S03a-001 [P1] Winset factories leak the handle when the core throws
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** src/c_api/scs_api.cpp:1409 (`scs_winset_2d`), :1449 (`scs_weighted_winset_2d`), :1496 (`scs_winset_with_veto_2d`), same pattern at :2000 (`WINSET_BINOP`). Unchanged from the report.
- **How I tried to refute it:**
  - Reachable? The pre-`try` checks cover null, counts, finiteness, distance type and shape weights, but not `k` or `threshold`. `k = 9` with 3 voters and `threshold = 2.0` reach the core, which throws after `new SCS_WinsetImpl{}`. Python's `_winset.py` forwards `int(k)` and `float(threshold)` with no check, so the path is reachable from Python too.
  - Measured what it says? A control run of 100 successful calls, each destroyed, shows 0 leaks, so the leak is from the failing path and not from the harness.
  - As severe as rated? The leak is 880 bytes per failed call, only on an error path, and nothing returned or shown changes. The identical pattern for profile handles, S03b-007, is rated P2. The rubric's P2 row ("robustness") fits better than P1.
- **Independent check:** `$S10/work/s03a_helpers_geometry/probe.cpp`, built Release with `$CXX_HELPER --capi --nomain`. `MallocStackLogging=1 leaks --atExit -- ./probe_rel leak 100` (output `leaks.out`): "calls=300 nulls=300", "3000 leaks for 264000 total leaked bytes", stacks through `scs_winset_2d + 224`, `scs_weighted_winset_2d + 308`, `scs_winset_with_veto_2d + 484`. Errors: "majority: k must be in [1, n] (got k=9, n=3).", "weighted_winset_2d: threshold must be in (0, 1] (got 2.000000)." Control `leak_ok`: "0 leaks for 0 total leaked bytes".
- **Differences from the report:** none in the facts (880 bytes and 10 blocks per call reproduce exactly). Only the severity differs. I did not look for an input that makes the boolean operations throw.
- **Duplicates and related:** S03b-007 (same pattern for profile handles, separate site). S04e-002 and S04f-014 are the missing-test effects of this finding.
- **Note for the fix plan:** allocate the handle after the core call returns (or hold it in `std::unique_ptr`), in the three factories, `WINSET_BINOP` and the profile constructors together.

### S03a-002 [P1] Unknown loss and distance enum values are silently replaced
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:235-236 (`to_cpp_loss` default returns QUADRATIC), :260-261 (`to_cpp_dist` default returns EUCLIDEAN). Callers: :679, :709, :743 (via `to_cpp_loss_config`), :852, :1085. `to_dist_config` :196-198 and `scs_calculate_distance` :643-646 reject the value.
- **How I tried to refute it:**
  - Reachable? None of `scs_distance_to_utility`, `scs_normalize_utility`, `scs_level_set_1d`, `scs_level_set_2d`, `scs_ic_polygon_2d` checks the enum before mapping. A direct C caller reaches them with any integer.
  - Really wrong? A loss type of 99 is not a documented value; the header lists 0 to 3 only. Returning quadratic results with `SCS_OK` is a silent substitution. Other functions in the same file reject the same bad value, so behaviour differs by entry point.
  - Allowed? No owner decision or contract says unknown values default; the report's own contract says they should be rejected.
  - Reach is narrow: R and Python map from strings, so only direct C callers (or a binding that forwards a raw integer) see it. That matches P1 "narrower reach".
- **Independent check:** `./probe_rel enum` (output `rel.out`): "distance_to_utility loss=99 d=2: rc=0 u=-4", "normalize_utility loss=99: rc=0 u=0.84", "level_set_1d loss=99 u=-4: rc=0 n=2 pts=-2 2", "level_set_2d dist=77: rc=0 type=0 r=1", "ic_polygon_2d dist=77: rc=0 n=16", against "calculate_distance dist=77: rc=1" and "winset_2d dist=77: NULL err='unknown SCS_DistanceType value'".
- **Differences from the report:** none.
- **Duplicates and related:** S03c-003 (same pattern for seat rule, boundary policy and objective enums); S03h-002 (header-level cause: C enums make bad values undefined); S04e-003 and S04f-012 (missing tests).
- **Note for the fix plan:** make both mappings return an error naming the bad value, and share the fix with S03c-003.

### S03a-003 [P1] `scs_level_set_to_polygon` does not validate a caller-supplied polygon
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:932-934 (`nd = n_vertices * 2`, capped at 8), :978-984 (`resize(n_vertices)` then fill only `i < 4`), :994-997 (`to_polygon` with `n_vertices`); superellipse `exponent_p` copied at :965 with only a finiteness check at :921-934. Header contract at include/scs_api.h:177 ("n_vertices (always 4)").
- **How I tried to refute it:**
  - Really wrong? For n_vertices 6, vertices 5 and 6 come from `std::vector<Eigen::Vector2d>::resize`, and Eigen's fixed-size default constructor does not initialise. In Release the values were 0 (fresh memory); under ASan they were the allocator fill pattern. Both are returned with `SCS_OK`, so the output is not data the caller gave.
  - Measured what it says? The Release zeros alone could have been real; the ASan run, which fills new memory with 0xbe, shows the pattern value -1.83255e-06, which proves the values are uninitialised.
  - Reachable from bindings? R `r_scs_level_set_to_polygon` (r/src/functions.c:183-190) copies `nrows(vmat)` into `n_vertices` and fills at most 4, so a hand-built 6-row matrix reaches it. Python's cffi `vertices[8]` array raises IndexError above 4 vertices, but its dict path passes any `exponent_p` (python/src/socialchoicelab/_functions.py:338).
  - `exponent_p` values below 1 are outside the shape's domain (the header says Minkowski p >= 1); 0 gives all-zero vertices and -2 or 5000 give inf and nan vertices, all `SCS_OK`.
- **Independent check:** `./probe_rel lvl6` and `./probe_asan lvl6` (`rel.out`, `asan.out`), starting from a genuine Manhattan level set at ideal (3, 4): Release "n=6: 4 4 3 5 2 4 3 3 0 0 0 0"; ASan "n=6: 4 4 3 5 2 4 3 3 -1.83255e-06 -1.83255e-06 -1.83255e-06 -1.83255e-06", rc 0 in both. `lvlneg`: "rc=2 err='vector'". `lvlexp`: "p=0: rc=0 ... 0 0 0 ...", "p=-2: rc=0 ... inf nan ...", "p=5000: rc=0 ... inf inf ...".
- **Differences from the report:** none of substance. The report's `n_vertices = 1<<30` overflow at :932 I did not run; the arithmetic (2^30 * 2 = 2^31 in `int`) is unambiguous by reading.
- **Duplicates and related:** S03a-003 states the cause. Effects: S05a-010 and S05b-005 (R `level_set_to_polygon`), S05c-009 (Python dict path, P2), S04e-005 (no test). Relates to S02a-009 as the report says.
- **Note for the fix plan:** in the C API, require `n_vertices == 4` for POLYGON and a finite `exponent_p >= 1` for SUPERELLIPSE, returning code 1 with an end-user message.

### S03a-004 [P1] `scs_pairwise_matrix_2d` buffer check is bypassed when `n_alts * n_alts` overflows
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:1246-1254 (`const int required = n_alts * n_alts;`), fill at :1287 (`out_matrix[i * n_alts + j]`).
- **How I tried to refute it:**
  - Reachable? Only `n_alts < 1` is checked before :1246, so 46341 passes. 46341 squared is 2,147,488,281, above INT_MAX, so `required` wraps negative and `out_len = 1` passes.
  - Measured what it says? With a real 92,682-double finite buffer except a NaN at index 0, the function returned rc 1 from the later NaN check, not 3 (BUFFER_TOO_SMALL). That can only happen if the size check passed.
  - Is the out-of-bounds write reachable? With fully finite data the core would build a 46341 x 46341 `Eigen::MatrixXi` (about 8.6 GB) and then write n_alts squared cells into a 1-cell buffer. I did not run that (memory and the five-minute limit). Python cannot reach it (Python sizes the buffer itself; S05c says cffi rejects the wrapped size), so it is direct C callers only.
  - As severe as rated? It is the SCP-003 pattern, which is rated P1, at a far lower count than `n * 2`. P1 is consistent.
- **Independent check:** `./probe_rel pair` and `./probe_asan pair`: Release "pairwise n_alts=46341 out_len=1: rc=1 err='alt_xy: non-finite value at index 0 ...'"; ASan/UBSan "scs_api.cpp:1246:31: runtime error: signed integer overflow: 46341 * 46341 cannot be represented in type 'int'", then the same rc 1.
- **Differences from the report:** none. As the report says, the out-of-bounds write itself was not demonstrated.
- **Duplicates and related:** SCP-003 states the general cause (unchecked count arithmetic); S03a-005, S03a-009, S03c-004 are other instances; S05a-003 is a related R-side `n_alts` trust issue (different place). S04e-001 is the missing-test effect.
- **Note for the fix plan:** compute sizes in 64-bit and reject counts whose product exceeds INT_MAX, with one shared helper for all SCP-003 sites.

### S03a-005 [P1] `scs_convex_hull_2d` computes `n_points * 2` before checking `n_points`
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:1129-1133 (scan with `n_points * 2`), range check only at :1133-1139.
- **How I tried to refute it:**
  - Reachable? The null check is the only check before :1129. `-1073741825 * 2` wraps to 2,147,483,646, which is positive, so `validate_finite_doubles` scans that many doubles.
  - A small negative count is caught as intended: `n_points = -5` gives rc 1 "n_points must be >= 1 (got -5)", because `-10` makes the scan a no-op. So the defect needs a specific large negative value, from a direct C caller only.
  - Measured what it says? ASan on a 4-double heap buffer reports a heap-buffer-overflow READ "0 bytes after 32-byte region" in `validate_finite_doubles` (scs_api.cpp:127) called from :1129. This is a real out-of-bounds read, not a harness artifact. In Release the scan stopped at index 74 on stray memory; it could also fault.
- **Independent check:** `./probe_rel hull` (`rel.out`): "hull n_points=-1073741825: rc=1 err='points: non-finite value at index 74 ...'". `./probe_asan hull` (`asan.out`): "scs_api.cpp:1129:51: runtime error: signed integer overflow: -1073741825 * 2", then "AddressSanitizer: heap-buffer-overflow ... READ of size 8 ... in validate_finite_doubles scs_api.cpp:127 ... scs_convex_hull_2d scs_api.cpp:1129".
- **Differences from the report:** the report saw index 49 in its run; I saw 74. The index depends on what memory follows the buffer and does not change the finding.
- **Duplicates and related:** SCP-003 (cause), S03a-004, S03a-009, S03c-004 (other instances); S04e-001 (missing test).
- **Note for the fix plan:** move the range check before any arithmetic and use the shared count helper.

### S03a-006 [P1] `scs_winset_interval_1d` does not reject NaN or Inf
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:1716-1740 (null and `n_voters >= 1` checks only); core include/socialchoicelab/geometry/winset_1d.h:43-98 (`std::sort` at :61; NaN pair means empty, :37-40).
- **How I tried to refute it:**
  - Really wrong? By hand, voters (0, 2, 3) and seat 1: voter 0 prefers (-1, 1), voter 2 prefers (1, 3), voter 3 prefers (1, 5); two of three agree on (1, 3). The function returns [1, 3], which is right. With voter 0 replaced by NaN the answer is still [1, 3] with `SCS_OK`, so the bad voter is ignored rather than reported. A NaN or Inf seat returns NaN/NaN, which is the same output as a true empty winset (seat 2 at the median), so the caller cannot tell bad input from "no winset".
  - Size of the effect: with one third of the voters NaN (50 to 19,550 voters, seat 50), every result was NaN/NaN ("empty"), because NaN voters never count as preferring. So NaN input can erase the winset, not only be ignored.
  - Reachable? Both canvases pass the user's `voters` plot argument straight to this function: python/src/socialchoicelab/plots.py:707 and r/R/competition_canvas.R:306 via r/src/winset_1d.c:33. Neither checks finiteness. An R `NA` becomes NaN.
  - `std::sort` with NaN breaks strict weak ordering (undefined behaviour). Under ASan, 40 trials up to 19,550 elements did not over-read in this libc++, so I could not show a crash; the undefined behaviour stands by reading.
- **Independent check:** `./probe_rel w1d` and `./probe_asan w1d` (`rel.out`, `asan.out`): "voters 0,2,3 seat 1 rc=0 lo=1 hi=3", "voters NaN,2,3 seat 1 rc=0 lo=1 hi=3", "voters Inf,2,3 seat 1 rc=0 lo=1 hi=3", "seat NaN rc=0 lo=nan hi=nan", "seat Inf rc=0 lo=nan hi=nan", "seat 2 (median, true empty) rc=0 lo=nan hi=nan". `sortnan.cpp` under ASan (`sortnan.out`): "n=5050 rc=0 lo=nan hi=nan" ... "done", exit 0.
- **Differences from the report:** none. The report's Open question 2 (keep NaN as the output-only "empty" marker) is still open and does not affect the verdict.
- **Duplicates and related:** S03a-006 states the cause. Effects: S05b-009 (R glue, P2), S04e-004 (no test).
- **Note for the fix plan:** check `voter_x` and `seat_x` with `validate_finite_doubles` / `std::isfinite` before the core call and return 1 with an end-user message; then S05b-009 needs no separate fix.
