# Stage 10 check of stage_02d_competition.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 6

The report was written at 3f19579. None of the competition headers changed in the early fix
(01f5aba), and every line the six findings cite is where the report says it is.

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S02d-001 | P1 | CONFIRMED | P1 | An Aggregator with zero votes walks towards (0, ..., 0) in 1D and 2D, from both sides; shifting the data by +100 still sends it towards 0. |
| S02d-002 | P1 | CONFIRMED | P1 | With `share_delta_proportional` nobody ever moves: 0 displacement after 30 rounds in C++ and after 20 rounds from Python. Q32 (which share change was meant) is open. |
| S02d-003 | P1 | CONFIRMED | P1 | `kReflect` with step 1e17 or inf never returns (C++ and Python); step 1e9 takes about 1.6 s for one move of one competitor. |
| S02d-004 | P1 | CONFIRMED | P1 | The signature prints 6 significant digits: 500.0001 and 500.0004 collide at resolution 1e-6, and a run at 3000 with step 1e-3 stops after round 0 as `kCycleDetected`. |
| S02d-005 | P1 | CONFIRMED | P1 | `std::normal_distribution` (initialization.h:72) and `std::uniform_real_distribution` (:89) lie outside Q4's Implies range; only the first one can be reached from the C API. |
| S02d-006 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | The core accepts a null StreamManager and silently drops jitter (shown from C++ and Python). Q7's Implies fix at the C API removes every user path, so the core-only gap is P2. |

### S02d-001 [P1] Aggregator with zero supporters moves towards the coordinate origin
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/competition/adaptation.h:110-118 (`supporter_mean` returns `PointNd::Zero` when the list is empty); strategy_registry.h:149-155 (heading = `normalize_or_zero(mean - position)`). Same lines as the report.
- **How I tried to refute it:**
  - Reachable? The Aggregator case reads `context.supporter_ideal_points[self_index]` with no check for an empty list, and the C API and both bindings accept "aggregator". Reachable whenever an Aggregator gets no votes.
  - Really wrong? I read the L&S NetLogo `aggregate` procedure in all six chapter models (references/.../LaverNetLogo/): Ch5 has `if (mysize > 0) [...]` with the comment "maintain current position if zero supporters"; Ch6 to Ch10 say the same. So the reference rule is to stand still. Moving towards the coordinate origin is not that rule or any other stated rule. It also depends on where the user puts (0, 0), which no spatial model should.
  - Allowed? The cross-cutting principle makes L&S a reference, not a target. But no document chooses "move towards the origin", and a rule that changes when the data are shifted cannot be an intended design choice.
  - Measured what it says? My scenario differs from the reviewer's, and I added a shifted copy and a 2D case. All agree.
- **Independent check:** work/s02d_competition/check.cpp, built with `$CXX_HELPER --nomain`, output in work/s02d_competition/check_out.txt:
  - `sign 1: aggregator 9(v=0) 8(v=0) 7(v=0) 6(v=0) final 5`
  - `sign -1: aggregator -9(v=0) -8(v=0) -7(v=0) -6(v=0) final -5`
  - `shift +100: aggregator 109 108 107 106 final 105`: the voters are at 101 to 103 and the Sticker at 102, so a coordinate-free rule would give a trajectory shifted by +100; instead the Aggregator still heads for 0.
  - `2D aggregator: (8 8)v=0 (7.29289 7.29289)v=0 ... final (5.87868 5.87868)`: it moves along the diagonal towards (0, 0), not towards the voters near (-5, 5).
- **Differences from the report:** none.
- **Duplicates and related:** S04d-008 (no test for this case) is an effect of this finding; this finding states the cause.
- **Note for the fix plan:** return a zero heading when the supporter list is empty, as L&S do, and add the test S04d-008 asks for.

### S02d-002 [P1] `share_delta_proportional` step policy never moves anyone
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/competition/step_policy.h:17-30 (`objective_delta` returns 0 without previous metrics) and :61-63; initialization.h:93-94. Same lines as the report.
- **How I tried to refute it:**
  - Reachable? The C API's `build_competitors` gives competitors no previous metrics, so round 0 always has a step of 0. Nobody moves, so the shares do not change, so every later step is also 0. Callers cannot seed history from the C API, R or Python.
  - Really wrong? To check that only the missing history causes it, I seeded prior metrics by hand in C++. The same run then moves (max displacement 14.87). So the policy works only if history is injected, which no public entry point can do.
  - Allowed? Q32 (whether the step should use the party's own share change or its gap to the leader) is unanswered. The fact that the policy never moves anyone is a defect under either reading, so the finding stands; only the fix depends on Q32.
- **Independent check:** check.cpp (part t002). Four competitors (Hunter, Aggregator, Predator, HunterSticker), 169 voters in 2D, c = 50, 30 rounds: `rounds 30 max displacement 0 step sizes final: 0 0 0 0`. With seeded prior metrics: `max displacement 14.8661`. From Python (work/s02d_competition/py_out.txt), Hunter, Aggregator and Predator, 121 voters, c = 100, 20 rounds: final positions equal the start positions.
- **Differences from the report:** none.
- **Duplicates and related:** S04d-009 (the test locks in the zero first step) is an effect. Q32 records the open design question.
- **Note for the fix plan:** the fix needs Q32 answered first.

### S02d-003 [P1] `kReflect` boundary policy loops forever for large or infinite steps
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/competition/boundary_policy.h:13-24 (`reflect_coordinate`, one bounce per loop pass). Same lines as the report.
- **How I tried to refute it:**
  - Reachable? `validate_step_policy` (competition_types.h:116-129) checks only `fixed_step_size < 0.0`, and the C API copies the step unchecked (scs_api.cpp:391). Python's `CompetitionStepConfig` passes `float(...)`. I reached the hang from Python.
  - Really wrong? Each loop pass reduces |value| by about two box widths. With |value| = 1e17 and width 2, the subtraction is lost to rounding, so the value never changes. With inf, `2*upper - inf` is -inf and the reverse is +inf, so the loop never ends.
  - Measured what it says? I used my own one-competitor run with an alarm that stops the process after 4 s, and a 6 s `timeout` for Python. A run that returns would print a final position.
- **Independent check:** `check reflect <step>` (work/s02d_competition/reflect_out.txt): `step 3: final -1 in 0.017 ms`, `step 1e+06: ... 1.6 ms`, `step 1e+09: ... 1568 ms`; with 1e17 and inf the run is stopped by the alarm (exit 142). Python, `boundary_policy="reflect"`, `fixed_step_size=inf`: stopped by the 6 s timeout (exit 124, py_out.txt). With 1e9 it returns `[-1.0]`.
- **Differences from the report:** none. Timings match the report's (1,580 ms for 1e9).
- **Duplicates and related:** S03c-002 (no finiteness check on step and termination doubles at the C API; same hang) and S02d-010 (no finiteness check in the core) are related. This finding states the hang's cause in the loop; S03c-002 and S02d-010 state the missing input check that lets inf reach it. Both fixes are needed: 1e17 is finite and still hangs.
- **Note for the fix plan:** use the closed form with `std::fmod`, and also reject non-finite steps; rejecting inf alone does not fix the 1e17 case.

### S02d-004 [P1] Cycle signature keeps only 6 significant digits, so runs stop early on false cycles
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/competition/state_signature.h:22-30 (`out << rounded` at the default stream precision); used at engine.h:297-350. Same lines as the report.
- **How I tried to refute it:**
  - Really wrong? `std::ostringstream` has a default precision of 6, so 500.0001 is written "500". I checked with my own values: the two signatures are equal at resolution 1e-6 although the positions differ by 300 resolution units.
  - Reachable? `stop_on_cycle` and `signature_resolution` are in the C API termination config and in the Python and R configs. I reproduced the early stop from Python as well as from C++.
  - Allowed? No document says the resolution is capped at 6 significant digits; the parameter's name says the opposite.
  - The -0 claim: `sig(-1e-9)` gives "-0" and `sig(1e-9)` gives "0", so two positions 2e-9 apart, which both round to 0, do not match. Confirmed.
  - Severity: cycle detection is off by default, so the reach is narrower than "every run". With it on, a run on a 0 to 1000 scale with a small step ends after round 0 and reports a cycle that does not exist. P1 fits.
- **Independent check:** check.cpp (part t004), check_out.txt:
  - `sig(500.0001,1e-6)=0:500,| sig(500.0004,1e-6)=0:500,| equal=1`
  - `sig(-1e-9,1e-6)=0:-0,| sig(1e-9,1e-6)=0:0,| equal=0`
  - A Predator chasing a larger Sticker, step 1e-3, cycle detection on: `start 3: rounds=20 early=0 reason=0` but `start 3000: rounds=1 early=1 reason=2 predator final=2999.999`. The same geometry, shifted, stops after one round with `kCycleDetected`.
  - Python, same run at 3000: final Predator position 2999.999 after 20 allowed rounds (py_out.txt), so the run stopped after round 0.
- **Differences from the report:** none.
- **Duplicates and related:** S04d-011 (the signature test uses small magnitudes) is an effect. S03c-006 (the C API silently replaces a resolution at or below 0, or NaN) is in the same code path but has a different cause.
- **Note for the fix plan:** build the signature from `llround(x / resolution)` integers, so that -0 and +0 also match.

### S02d-005 [P1] Two more `std::` distribution / `engine()` sites missed by Q4's Implies list
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/competition/initialization.h:71-80 (`std::normal_distribution` in `random_unit_heading`) and :88-92 (`std::uniform_real_distribution` in `initial_step_size`). Decision: Q4. Same lines as the report.
- **How I tried to refute it:**
  - Already in Q4's Implies? Implies lists `initialization.h:55-67`. That range holds `random_uniform_position` and the 1D `bernoulli_distribution` branch of `random_unit_heading` (lines 62-67). The 2D `normal_distribution` starts at line 72, and `initial_step_size` is at 83-97. Both are outside the listed range, so they are additional instances, which the rubric (Owner decisions, rule 1) says to report.
  - Reachable? `random_unit_heading` in 2D is called from strategy_registry.h:105, 146, 191 and 226 and from adaptation.h:132 (`random_in_backward_halfspace`), so every random 2D Hunter or HunterSticker heading uses it, from round 0 when no heading is given. `initial_step_size` is called only from `initialize_competitors` (initialization.h:191). The report's own contracts section says that function cannot be reached from the C API, so the second site affects C++ callers only.
  - Really wrong? Under [rand.dist.general], the algorithm a `std` distribution uses is not specified by the standard, so libc++ and libstdc++ may give different values for the same engine output. Q4 requires portable draws.
  - I could not show a libc++ against libstdc++ difference: no GCC is installed and installs are not allowed.
- **Independent check:** by reading. initialization.h:72 `std::normal_distribution<double> dist(0.0, 1.0);`, :76 `heading[d] = dist(prng.engine());`, :89-91 `std::uniform_real_distribution<double> dist(config.min_step_size, config.max_step_size); return dist(prng.engine());`. Call sites from `grep -rn random_unit_heading include src`.
- **Differences from the report:** the report says the headings differ "from round 1 onwards". They can also differ in round 0, when a Hunter starts without a heading (strategy_registry.h:105). The report does not say that `initial_step_size` cannot be reached from the C API, R or Python. The pitfall the report gives for the fix (`PRNG::uniform_real` needs min < max, but `validate_step_policy` allows min == max) is right: competition_types.h:136 rejects only min > max.
- **Duplicates and related:** S04d-007 (seeded tests cannot detect portability changes) is an effect. SCP-004 (compiler-dependent voter draw order) and the Q4 Implies list are related Q4 items with different code.
- **Note for the fix plan:** add initialization.h:71-92 to the Q4 work list, together with step_policy.h:44-59.

### S02d-006 [P1] Core engine runs without a `StreamManager`; jitter is then silently dropped
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** include/socialchoicelab/competition/engine.h:285-291 (accepts `stream_manager == nullptr`); step_policy.h:42-48 (jitter is used only when `stream_manager != nullptr`); strategy_registry.h:98-102, 127-131, 139-143 (Hunter throws only when it needs a draw). The C API passes `mgr ? &mgr->mgr : nullptr` (scs_api.cpp:4192-4193). Decision: Q7. Same lines as the report.
- **How I tried to refute it:**
  - Real? Yes. In C++ with `nullptr`, `jitter = 0.5` gives steps of exactly 1 and no error. With a StreamManager the steps vary (0.92, 0.63, ...). A 2D Hunter without one throws partway through the run.
  - Reachable today? Yes. Python `competition_run` defaults `stream_manager=None` and passes NULL (_competition.py:593); R passes `.sm_ptr_optional(stream_manager)`. From Python, a 1D Hunter with jitter 0.5 and no StreamManager ends at exactly 0.0, and with one it ends at 0.235.
  - Already decided? Q7's Implies says "`scs_competition_run` and `competition_run` in R/Python should require a `StreamManager`". Once that decided change lands, no C API, R, Python or website call can reach the core with `nullptr`. The experiment runner always owns its own StreamManager. The silent jitter drop shown to users today is therefore covered by decided work.
  - What remains new: the core function itself still accepts `nullptr`, and `step_policy.h` still has the silent fallback. That matters only to direct C++ callers, and to defence in depth if a future entry point forgets the check. That is a robustness problem, P2 under the rubric, not a P1 contract break with user-visible reach.
- **Independent check:** check.cpp (part t006), check_out.txt: `nullptr, jitter 0.5: steps 0 1 1 1 1 final 1 (no error)`; `with SM, jitter 0.5: steps 0 0.923002 0.633662 0.570023 0.624358 final 0.58205`; `2D hunter nullptr threw: BuiltInStrategyService::adapt: Hunter requires a StreamManager when performance drops in dimensions > 1.` Python (py_out.txt): `no stream_manager, jitter 0.5, final pos [0.0]` and `with stream_manager, final pos [0.23500483564587848]`.
- **Differences from the report:** the report rates the core gap as P1 and lists it as outside Q7's Implies. The user-visible effect (jitter silently ignored) is real, but the decided C API and binding change removes it. The point about the R docs is right: utils.R:120-121 says jitter is "noise magnitude added to each step", but step_policy.h:46 multiplies by (1 + U(-j, j)), and only for `kind = "fixed"`.
- **Duplicates and related:** S04d-012 (no test for the missing-StreamManager error) and S06d-016 (fixtures run without a StreamManager) are effects. S05a-015 (jitter documentation) states the documentation part.
- **Note for the fix plan:** do this together with the Q7 C API change: throw at core entry when the StreamManager is null, and remove the silent jitter fallback in step_policy.h:42.
