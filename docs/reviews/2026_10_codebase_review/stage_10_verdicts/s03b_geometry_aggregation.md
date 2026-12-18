# Stage 10 check of stage_03b_geometry_aggregation.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 6

The report was written at `e6772eb`. The C API code has not changed between that commit and `cbeb486`: every line number the report gives still points at the code it describes. Work folder: `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s03b_geometry_aggregation/` (`$W` below).

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S03b-001 | P0 | CONFIRMED | P0 | All seven tie-break entry points abort the process (exit 134) on an unregistered stream name, from C, Python and R, even with no tie. |
| S03b-002 | P1 | CONFIRMED | P1 | A count of -1073741825 makes `n * 2` overflow; ASan shows the validator reading past the caller's buffer at 2157, 2244, 2281. |
| S03b-003 | P1 | CONFIRMED | P1 | Two alternatives at the same point give indices [0, 0] in Python and [1, 1] in R; the pairwise matrix shows both are uncovered. |
| S03b-004 | P1 | CONFIRMED | P1 | With my own voters, the Yolk turns NaN with SCS_OK from 2e7 (five voters) or 3e7 (triangle), and `core_2d` then raises "alternative_point[0] is not finite". |
| S03b-005 | P1 | CONFIRMED | P1 | By reading: both draws are arguments of one `emplace_back` call, whose evaluation order C++ leaves unspecified; no second compiler here to observe it. |
| S03b-006 | P1 | CONFIRMED | P1 | Out-of-range indices return SCS_OK; the majority predicate returns 1 for 3, 999 and -1 even in a cycle; Python passes them, R rejects them. |

### S03b-001 [P0] Unregistered stream name throws through the C boundary and aborts the process
- **Verdict:** CONFIRMED
- **Severity after check:** P0
- **Where it is now:** src/c_api/scs_api.cpp:3024-3040 (`resolve_prng`, `get_stream` at 3036); call sites 3118, 3190, 3222, 3297, 3395, 3821, 3867, each before its `try`. Throw at include/socialchoicelab/core/rng/stream_manager.h:96-101. Same lines as the report.
- **How I tried to refute it:**
  - Reachable? I looked for an earlier check of the stream name in the C API, Python (`_resolve_tb`) and R (`.tb_args`). None exists. All seven call sites call `resolve_prng` outside the `try` (read lines 3189-3193 and the others).
  - Does it need a tie? No. My profile has a unique plurality winner (2 votes against 1). All seven functions still aborted, because `resolve_prng` runs before the rule.
  - Harness effect? Each case runs in its own forked child. With the registered name, all seven return rc=0. The only change is the name. As a control, `scs_profile_impartial_culture` with the same wrong name returns NULL with the message, because it calls `get_stream` inside `try`.
  - Severity: the rubric lists "exception escaping a C boundary" as a P0 example. A mistyped stream name is ordinary user input in both languages, and the interpreter dies.
- **Independent check:** `$W/f001_escape.cpp` (run `$W/f001_escape`, output `$W/f001_escape.out`): for "typo", all seven lines read `libc++abi: terminating due to uncaught exception of type std::invalid_argument: StreamManager: stream name not in registered set (typo?): "typo"` and `CHILD KILLED by signal 6`. Python `$W/f001_py.py` (`$W/f001_py.out`): `registered: 0`, then the same libc++abi line, `exit 134`, inside a `try/except`. R `$W/f001_r.R` (`$W/f001_r.out`): the same libc++abi line, `exit 134`, inside `tryCatch`.
- **Differences from the report:** none.
- **Duplicates and related:** S04f-002 (missing test for this path; an effect). S05b-010 is a different stream-name issue (raw bytes), not the same cause.
- **Note for the fix plan:** move each `resolve_prng` call inside its `try`, or make `resolve_prng` catch and return INVALID_ARGUMENT; add one test per entry point in C, R and Python.

### S03b-002 [P1] Array lengths are computed by multiplication before the counts are range-checked
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp at the lines the report lists (for example 2157, 2244, 2281 for the `n * 2` calls, 2685, 2883, 2988). `validate_finite_doubles` at 123-138 trusts `count`. include/socialchoicelab/geometry/uncovered_set.h:239 (`res * res`). Unchanged.
- **How I tried to refute it:**
  - Reachable? `scs_has_condorcet_winner_2d` and `scs_condorcet_winner_2d` check no count before the validator. `scs_copeland_scores_2d` checks `n_alts` but not `n_voters` (read 2190-2205 for the winner variant, same pattern). So a negative count reaches `n * 2`.
  - Real memory error, or just a crash on a bad pointer? Under ASan each case reports `stack-buffer-overflow` in the validator, after UBSan's `signed integer overflow: -1073741825 * 2` at 2244, 2281 and 2157. The validator reads past the caller's 6-element buffer.
  - Control: `n_alts = -1` (no overflow) gives rc=2 "vector" and no crash (that is S03b-009, a P2). So the crash comes from the overflow, as claimed.
  - `scs_draw_voters` and `scs_profile_export_rankings` sub-cases: not run (each needs 16 to 32 GB). By reading 2883-2914: `needed = n_voters * n_dims` wraps to a negative value, `out_len < needed` is false, and the copy loop `i < needed` writes nothing, so SCS_OK is returned with an unwritten buffer. Lines 2988-3001: `required` wraps, and the write index `v * n_alts + rank` is also computed in `int`. The logic is as the report says.
  - Severity: R and Python pass real lengths, so only direct C callers with absurd counts reach it. P1 (narrower reach) fits.
- **Independent check:** `$W/f002_overflow.cpp`. Plain build (`$W/f002_plain.out`): `has_condorcet_winner_2d n_alts=-1073741825 CHILD KILLED by signal 11`, the same for `condorcet_winner_2d` and `copeland_scores_2d` with `n_voters=-1073741825`. ASan build (`$W/f002_asan.out`): `scs_api.cpp:2244:47: runtime error: signed integer overflow: -1073741825 * 2`, then `AddressSanitizer: stack-buffer-overflow`; the same at 2281:58 and 2157:58.
- **Differences from the report:** the plain-build crash here is SIGSEGV (signal 11), not SIGBUS (exit 138). Which signal you get depends on the address; the cause is the same. The draw_voters and export cases are logic only, as the report says.
- **Duplicates and related:** SCP-003 states the pattern. Other instances of the same root cause: S03a-004, S03a-005, S03a-009, S03c-004. Missing tests: S04e-001, S04f-005.
- **Note for the fix plan:** one shared count-range helper for the whole C API (S03a, S03b, S03c sites together), with sizes in `int64_t` or `size_t`.

### S03b-003 [P1] Duplicate alternatives are reported as the same index
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:2093-2098 (`find_alt_index`), used at 2390 (uncovered set) and 2295 (Condorcet winner). Unchanged.
- **How I tried to refute it:**
  - Is [0, 1] really the right answer? I worked it out independently with `pairwise_matrix_2d` on the same input. Alternatives 0 and 1 tie with each other and both beat alternative 2. Neither of 0 and 1 beats the other, so neither covers the other, and both are uncovered. The correct set is {0, 1}.
  - Order effect? With the duplicates at positions 1 and 2, the result is [1, 1]. So it always reports the first copy twice.
  - Control: two nearby but distinct points give the single correct index [1].
  - Both languages: Python gives `[0, 0]`; R gives `1 1` (1-based; the correct answer is `1 2`).
  - `-0.0` and `0.0`: `[0, 0]` as well, as the report says.
- **Independent check:** `$W/f003_dup.py` (`$W/f003_dup.out`): `dup at 0,1; far alt 2 -> [0, 0]`, `dup at 1,2; alt 0 far -> [1, 1]`, `no dup (control) -> [1]`, pairwise matrix `[[0 0 1] [0 0 1] [-1 -1 0]]`. `$W/f003_dup.R` (`$W/f003_dup_r.out`): `[1] 1 1`.
- **Differences from the report:** none.
- **Duplicates and related:** S04f-003 (missing test; an effect). No other report states this cause.
- **Note for the fix plan:** return indices from the core; the owner chooses between accepting duplicates with correct indices and rejecting them (report's open question 4).

### S03b-004 [P1] Yolk returns NaN with SCS_OK at large coordinates; `scs_core_2d` then rejects valid input with a misleading error
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:2066-2072 (copies the Yolk result and returns SCS_OK with no finiteness check); include/socialchoicelab/geometry/yolk.h:432 (`alpha = spread * 0.6`), 458-459 (`gap`, `step`); include/socialchoicelab/geometry/core.h:162 (Yolk centre is the first candidate). Moved slightly from the report's 2067-2071 and 2330; same code.
- **How I tried to refute it:**
  - Is the step really not scale-free? By reading: `step = 0.6 * spread * gap / (iter + 1)`, where `gap` is itself a length. So the step scales with the square of the coordinates, while it is applied to a unit normal. Scaling everything by m multiplies the step by m squared, not m.
  - Is it the reviewer's voters only? I used two voter sets of my own: five generic voters, and the triangle (0,0), (4,0), (0,3). Both turn NaN, at 2e7 and at 3e7. Below that, the answer drifts with m (triangle r/m 1.333 at m=1, 1.202 at 1e7, 1.07 at 2e7), so the result also depends on the units.
  - Is the error message misleading? Yes. At 3e7 Python raises `SCSInvalidArgumentError: alternative_point[0] is not finite`. The caller passed only voters, all finite. The error code is INVALID_ARGUMENT, which blames the input.
  - Decided? Q14 keeps the Yolk unbound and lists "Recheck `core_2d` when the solver is replaced". It does not list this NaN or the message. S02b-002 covers the same step rule but a different effect (no movement at ordinary scale). So it is not decided work.
  - Severity: coordinates of 2e7 and above are unusual but possible (counts, money). `core_2d` is bound in both languages. It gives an error, not a wrong number. P1 fits.
- **Independent check:** `$W/f004_yolk.cpp` (run `$W/f004_yolk`, output `$W/f004_yolk.out`): five voters `m=1e+07 yolk rc=0 ... r/m=0.05867 | core rc=0 found=0`, `m=2e+07 yolk rc=0 c/m=(nan,nan) r/m=0 | core rc=1 found=-1 err="alternative_point[0] is not finite"`; triangle `m=2e+07 ... r/m=1.07`, `m=3e+07 yolk rc=0 c/m=(nan,nan)`. Python `$W/f004_core.py` (`$W/f004_core.out`): `30000000.0 raised SCSInvalidArgumentError : alternative_point[0] is not finite`.
- **Differences from the report:** the threshold depends on the voters. It was 2e7 for one of my sets, against the report's "3e7 and above". Not material.
- **Duplicates and related:** S02b-002 states the root cause (the step rule at yolk.h:457-459). S03b-004 is a separate consequence of that rule. S02b-009 (no limit on `n_sample`) is related but different.
- **Note for the fix plan:** the solver replacement for S02b-002 should be scale-free and come with a large-coordinate test. Until then, `scs_yolk_2d` should check that its outputs are finite.

### S03b-005 [P1] Alternative coordinates drawn in compiler-dependent order
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:2779 (`alts.emplace_back(prng.uniform_real(lo, hi), prng.uniform_real(lo, hi));`) and 2836 (the same with `prng.normal(mean, stddev)`). Unchanged.
- **How I tried to refute it:**
  - Is the order really unspecified? Yes. The C++ standard ([expr.call]) says the initializations of the parameters of a call are indeterminately sequenced with respect to each other. Both draws advance the same `prng`, so the first draw can become x or y, depending on the compiler.
  - Is it already in the Q4 Implies list? No. Q4 lists `profile_generators.h:65-151` (SCP-004's sites), not these C API lines. The rubric says to report additional instances with `Decision: Q4`, which the report does.
  - Is `scs_draw_voters` affected? The report says no. I did not re-check `voter_sampler.h`, because that part is not a claim of a defect.
  - Can I observe it? No. Only Apple clang is installed here (no GCC in `/opt/homebrew/bin` or `/usr/local/bin`), so I could not see two compilers disagree.
- **Independent check:** by reading, lines 2778-2780 and 2835-2837 as quoted above. No run, because one compiler cannot show an unspecified order.
- **Differences from the report:** none.
- **Duplicates and related:** SCP-004 states the same cause in the core generators (`profile_generators.h:71, 112`). S04d-007 and S04f-007 are the missing tests (effects).
- **Note for the fix plan:** draw x and y into named locals, as part of the Q4 RNG work, in the same change as SCP-004.

### S03b-006 [P1] Condorcet and majority predicates accept out-of-range indices (S02c-004 passes through the C API)
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:3978-4024 (no `alt_idx` check); include/socialchoicelab/aggregation/condorcet_consistency.h:39-55 (`pairwise_count` leaves `pos_a = -1`), 115-142. Unchanged.
- **How I tried to refute it:**
  - Memory error? I wanted to know whether an out-of-range index also reads out of bounds. It does not: `pairwise_count` only compares values in each ranking, and ASan reports nothing. The result is a wrong value, not a crash.
  - Is the value wrong? Yes. On a Condorcet cycle, the majority predicate returns 0 for every valid index but 1 for 3, 999 and -1. With a Condorcet winner, it still returns 1 for those indices. The Condorcet predicate returns 1 for them when there is no winner and 0 when there is. `scs_is_pareto_efficient` rejects the same indices with an end-user message.
  - R and Python: Python returns `True` for 3, 999 and -1. R rejects 4, 1000 and 0 ("alt 4 is out of range [1, 3]"). The languages differ, which the rubric rates P1.
- **Independent check:** `$W/f006_idx.cpp` (ASan build, output `$W/f006_idx.out`): `cycle, no CW ... idx=999 condorcet rc=0 out=1 | majority rc=0 out=1 | pareto rc=1 ... "winner=999 is out of range [0, 3)"`, and for valid indices `majority rc=0 out=0`. Python `$W/f006_py.py` (`$W/f006_py.out`): `999 True True`, `-1 True True`. R `$W/f006_r.R` (`$W/f006_r.out`): `"is_majority_consistent: alt 1000 is out of range [1, 3]."`.
- **Differences from the report:** the failure scenario names only a profile with a Condorcet winner. The majority predicate returns 1 for out-of-range indices on every profile I tried, including a cycle.
- **Duplicates and related:** S02c-004 states the cause (core). S03b-006 is its C API effect. S04d-006 and S04f-004 are the missing tests.
- **Note for the fix plan:** fix once in the core (S02c-004); one C API test and one Python test then cover S03b-006.
