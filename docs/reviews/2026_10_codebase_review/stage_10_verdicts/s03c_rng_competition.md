# Stage 10 check of stage_03c_rng_competition.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 5

The report was written at e6772eb. The code it cites has not changed since: every line
number in the five findings still points at the same code at cbeb486.

All runs are in `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s03c_rng_competition/`:
`check.cpp` (one program, each case in a forked child with a 5 s alarm; output in
`check_release.txt`), `ovf.cpp` (overflow under ASan; `ovf_asan.txt`), `py_check.py`
(Python bindings; `py_check.txt`), `web_check.py` (website through FastAPI `TestClient`;
`web_check.txt`). Build: `$CXX_HELPER --capi --nomain check.cpp check`, run `./check`.

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S03c-001 | P1 | CONFIRMED | P1 | Experiment entry point has no finiteness check; NaN position with 0 rounds returns OK with NaN in the result, from C and Python. |
| S03c-002 | P1 | CONFIRMED | P1 | Inf and 1e17 steps with reflect hang (also from Python and from a valid website request); NaN jitter and epsilon silently change behaviour. |
| S03c-003 | P1 | CONFIRMED | P1 | seat_rule, boundary_policy and objective 99 run silently as the first enumerator; step kind and strategy 99 are rejected. |
| S03c-004 | P1 | CONFIRMED | P1 | n_competitors or n_voters 1073741825 with n_dims 2 wraps the count, skips validation and crashes (SIGSEGV) in run and experiment. |
| S03c-005 | P1 | CONFIRMED | P1 | strategy_kinds with a null buffer crashes with SIGSEGV; a short buffer returns 1 (INVALID_ARGUMENT) where siblings return 3. |

### S03c-001 [P1] `scs_competition_run_experiment` does not check positions, headings or voters for finiteness
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:4436-4503 (no `validate_finite_doubles` between the count check at :4448-4452 and `try` at :4453); compare `scs_competition_run` :4150-4158. Contract: docs/architecture/c_api_design.md:87-92. Same lines as the report.
- **How I tried to refute it:**
  - Looked for a check elsewhere on the path (a caller, a core check before use). The Python wrapper `competition_run_experiment` (`_competition.py:616-680`) and R pass values straight through; the core only checks when it computes a distance, so it catches some cases with an unrelated message and misses others.
  - Ran the finding's inputs and nearby ones. NaN position, `max_rounds=0`: `scs_competition_run` rejects it; the experiment returns a handle and `run_final_positions` gives `(nan,0.1)`. NaN position with 2 rounds: `alternative_point[0] is not finite`. Inf voter with 3 rounds: `ideal_point[1] is not finite` (the report showed Inf voter with 0 rounds returning OK; with rounds > 0 the core catches it, with a message that does not name the input). NaN heading on Stickers: OK, no error. NaN heading on a Hunter: `alternative_point[0] is not finite`.
  - Checked that `scs_competition_run` really does reject the same inputs (it does, with `competitor_positions: non-finite value at index 0 ...` and `voter_ideals: non-finite value at index 3 ...`), so the difference is between the two entry points, not a shared gap.
  - Severity: a contract break reachable from R and Python, giving a silent NaN result (0 rounds) or an unhelpful message. Not wrong numbers on ordinary input, so P1 fits.
- **Independent check:** `check.cpp`, section `S03c-001`. Decisive lines: `run        pos NaN rounds=0: ERROR 'competitor_positions: non-finite value at index 0 ...'`, `experiment pos NaN rounds=0: OK handle rc=0 final=(nan,0.1),(0.9,0.9)`, `experiment sticker heading NaN: OK handle rc=0`. Python (`py_check.py exp_nan0`): `exp max_rounds=0 NaN position: OK, handle returned, no error`; `exp_nan2`: `SCSError scs_competition_run_experiment failed: alternative_point[0] is not finite`.
- **Differences from the report:** the report's "Inf voter → OK handle" holds for 0 rounds; with rounds > 0 the core rejects it as `ideal_point[1] is not finite`. Otherwise none.
- **Duplicates and related:** S04e-004 (no test covers it, effect); S06b-001 area lists it (effect). S05d-014 lead mentions the Python reach. This report states the cause.
- **Note for the fix plan:** one shared validation helper for both run entry points, together with the Q10 bounds helper.

### S03c-002 [P1] Step and termination doubles are not checked for finiteness; `Inf` step with `reflect` hangs
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:373-397 (`to_cpp_step_config`), :464-477 (`to_cpp_termination_config`); the loop that hangs is `detail::reflect_coordinate`, include/socialchoicelab/competition/boundary_policy.h:15-22. Same lines as the report.
- **How I tried to refute it:**
  - Read both converters: they copy every double without a check. The core loop `while (value < lower || value > upper)` reflects by one box width per pass, so Inf never leaves the loop (Inf becomes -Inf and back) and 1e17 needs about 1e17 / width passes.
  - Ran all of the finding's cases with a manager. `step=Inf reflect` and `step=1e17 reflect`: killed after 5 s. Controls `step=0.2 reflect` and `step=1e6 reflect` return. `step=Inf project`: returns at the box corners `(2,2),(-1,2)` with no error. `step=NaN`: `alternative_point[0] is not finite`. `jitter=NaN` gives exactly the `jitter=0` result while `jitter=0.5` differs, so NaN jitter is silently dropped. Two Stickers with `position_epsilon=1e-9` stop at round 1 (reason 1); with NaN they run all 40 rounds. `signature_resolution=Inf`: stops at round 1 as a cycle (reason 2), against round 4 with 1e-6.
  - Checked reachability past the C API: Python `fixed_step_size=inf, boundary_policy="reflect"` did not return in 8 s. The website accepts `fixed_step_size` with only `ge=0.0` (`backend/app/models.py:39`), so a valid JSON request with `fixed_step_size: 1e17` and `reflect` did not return in 10 s through `TestClient`, while 2 with reflect and 1e17 with `project_to_box` return HTTP 200.
  - Severity: a hang reachable from both bindings and one website request; no wrong number is returned. P1 fits; it is not P0 because nothing wrong is shown, but see the note.
- **Independent check:** `check.cpp`, section `S03c-002`: `step=Inf   reflect: KILLED by signal 14 (HANG > 5 s)`, `step=1e17  reflect: KILLED by signal 14 (HANG > 5 s)`, `jitter=NaN: ... final=(0.698832,0.137427),(0.317914,1.04552)` equal to `jitter=0`, `stickers conv eps=NaN : OK rounds=40 early=0`, `aggr cycle sigres=Inf : OK rounds=1 early=1 reason=2`. `py_check.txt`: `inf_reflect: TIMEOUT after 8 s (killed)`. `web_check.txt`: `1e17 reflect: TIMEOUT after 10 s (killed)`.
- **Differences from the report:** the hang is not only a finiteness gap. A finite 1e17 step also hangs, so a boundary finiteness check alone would not fix it; the core loop (S02d-003) must be fixed. The report lists 1e17 and S02d-003, so this is a matter of emphasis. The website reach with a finite value is not in the report.
- **Duplicates and related:** S02d-003 (core cause of the hang), S02d-010 (core validation accepts NaN and Inf, cause of the rest); S04d-010, S04d-017, S04e-004, S06b (missing tests, effects); S05a and S05d leads (binding reach, effects). S02d-003 and S02d-010 state the cause; S03c-002 is the C boundary effect.
- **Note for the fix plan:** fix `reflect_coordinate` in closed form (modulo twice the width), validate the doubles in the core `validate_*` functions, and give the website step fields an upper bound.

### S03c-003 [P1] Unknown seat rule, boundary policy and objective values silently become defaults
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:360-371 (`to_cpp_seat_rule`), :399-412 (`to_cpp_boundary_policy`), :414-425 (`to_cpp_objective_kind`); the throwing siblings are :341-358 and :373-389. Same lines as the report.
- **How I tried to refute it:**
  - Read the three `default:` branches: each returns the first enumerator. No caller in the C layer checks the value first.
  - Ran 99 (and -1 for the boundary) for each: all return a handle, empty error, identical to the valid run. Step kind 99 and strategy 99 return `unknown ...` errors, as the report says.
  - Tested that the substitution changes behaviour, not only that it is silent: with 3 seats and the seat-share objective, Hare gives a run, while `seat_rule=99` fails with `plurality_top_k_seat_allocation: seat_count must not exceed the number of competitors.` So 99 runs Plurality, not anything the caller asked for.
  - Reach: R (`utils.R:205-218`) and Python (`_competition.py:129-138`) reject unknown strings, so only direct C callers reach it. The report says so. P1 matches the sibling S03a-002.
- **Independent check:** `check.cpp`, section `S03c-003`: `seat_rule=99 : OK ... err=''`, `boundary=99 : OK`, `boundary=-1 : OK`, `objective=99 : OK`, all with `final=(0.499221,0.124951),(0.924445,0.79976)` as the valid run; `99   seats=3 obj=seat: ERROR 'plurality_top_k_seat_allocation: ...'` against `hare seats=3 obj=seat: OK`.
- **Differences from the report:** none.
- **Duplicates and related:** S03a-002 (same pattern for loss and distance enums in another slice; separate instance, same fix).
- **Note for the fix plan:** throw `std::invalid_argument` naming the value and the valid values in all three, like `to_cpp_step_config`.

### S03c-004 [P1] `n_competitors * n_dims` and `n_voters * n_dims` overflow before any range check; the check is then skipped and the loops read out of bounds
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:4150-4155 (products passed to `validate_finite_doubles`, which returns true for `count <= 0` at :125); :4464-4476 (experiment bounds loops, no product check); :335 and :514-515 (`build_points_nd`, `build_competitors`); :4659, :4690, :4726 (`needed` in the `run_final_*` accessors). Same lines as the report.
- **How I tried to refute it:**
  - Worked the arithmetic: 1073741825 × 2 = 2147483650, above INT_MAX; in practice it wraps to -2147483646, `validate_finite_doubles` sees `count <= 0` and returns true, and the bounds loop then reads `competitor_positions[i * 2 + d]` far past a 4-double buffer.
  - Ran it in the release build: run and experiment with `n_competitors = 1073741825` both die with SIGSEGV, and `n_voters = 1073741825` does too (the report did not run the voter case). Under the ASan helper both entry points stop with an AddressSanitizer stack read error inside `scs_competition_run` / `scs_competition_run_experiment`. (The library frames have no line numbers because `DYLD_LIBRARY_PATH` loads the release `libscs_api`, so the UBSan overflow line was not reproduced; the crash location is.)
  - Checked the `n_dims > 2` part with a small count: `n_dims=3` is rejected cleanly by the core (`validate_bounds: competition currently supports only 1D or 2D bounds.`), so it only matters combined with a large count, as the report says.
  - Reach: only direct C callers that pass a count inconsistent with the buffer; R and Python pass real lengths. The accessor overflow needs more than 2^31 stored values and is by logic only, as the report says. P1 matches S03a-004.
- **Independent check:** `check.cpp`, section `S03c-004`: `run        n_comp=1073741825 n_dims=2: KILLED by signal 11`, `experiment n_comp=1073741825 n_dims=2: KILLED by signal 11`, `run        n_voters=1073741825 n_dims=2: KILLED by signal 11`. `ovf_asan.txt`: `ERROR: AddressSanitizer: stack-overflow ... in scs_competition_run+0x270` and `... in scs_competition_run_experiment+0x244`.
- **Differences from the report:** the voter-count product crashes the same way (shown here, named but not run in the report). Otherwise none.
- **Duplicates and related:** SCP-003 and S03a-004 (same pattern elsewhere), S03a-009 (other `n * 2` sites), S05b (R glue `int` products), S04e-001 (no test, effect). Separate instances of one pattern; no single report owns the cause.
- **Note for the fix plan:** reject `n_dims` outside {1, 2} and counts above `INT_MAX / n_dims` before any arithmetic, in the shared helper for S03c-001.

### S03c-005 [P1] `scs_competition_trace_strategy_kinds` dereferences a null output buffer and returns the wrong code for a short one
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:4415-4434. Same lines as the report.
- **How I tried to refute it:**
  - Read the function: it checks `trace` only, then `out_len < n` returns `SCS_ERROR_INVALID_ARGUMENT`, then writes `out_kinds[i]` with no null check.
  - Ran a null buffer with `out_len=2`: SIGSEGV. Ran `out_len=1` for two competitors: `rc=1` with `out_len too small`, while `round_vote_totals` and `final_vote_shares` with a short buffer return 3 (BUFFER_TOO_SMALL) and `round_vote_totals` with a null buffer returns 1 with `output buffer must not be null`.
  - Checked the enum-order part: a run with all five kinds 0 to 4 returns `0 1 2 3 4`, so the `static_cast` is right today, as the report says.
  - Reach: direct C callers only (the bindings allocate the buffer). Unchecked null pointer is a rubric P1 example.
- **Independent check:** `check.cpp`, section `S03c-005`: `strategy_kinds NULL out_len=2: KILLED by signal 11`, `strategy_kinds out_len=1: rc=1 (INVALID_ARGUMENT=1 BUFFER_TOO_SMALL=3)`, `round_vote_totals out_len=1: rc=3`, `strategy_kinds all five: rc=0 -> 0 1 2 3 4`.
- **Differences from the report:** none.
- **Duplicates and related:** S04e-005 (no test, effect); S05b mentions the same `static_cast` reliance in R's `STRATEGY_LABELS` (related, Q8).
- **Note for the fix plan:** use `copy_int_vector` with an explicit `to_c_strategy_kind` mapping, and handle the Q8 removal of `hunter_sticker` at the same time.
