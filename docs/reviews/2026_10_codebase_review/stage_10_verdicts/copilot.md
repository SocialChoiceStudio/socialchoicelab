# Stage 10 check of copilot_findings.md
Model: Opus 5.5   Checked at: cbeb486 (website 03d9c52)   Findings checked: 2

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| SCP-003 | P1 | CONFIRMED | P1 | n_sites = -1073741825 crashes all Voronoi C API calls (exit 139, ASan read in validate_finite_doubles); n_sites = -1 and -1073741824 get a clean error. |
| SCP-004 | P1 | CONFIRMED | P1 | Apple clang draws x before y; the other order gives 12 of 25 different rankings for one seed. GCC's order was not observed here. |

### SCP-003 [P1] Voronoi input check overflows on huge site counts
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** src/c_api/scs_api.cpp:1787 (`validate_voronoi_inputs`, `n_sites * 2`), helper `validate_finite_doubles` at :123 to :138. Called from `scs_voronoi_cells_2d_size` (:1818), `scs_voronoi_cells_2d` (:1851) and `scs_voronoi_cells_2d_heap` (:1921). Same lines as the report.
- **How I tried to refute it:**
  - Reachable? Nothing checks `n_sites` before `validate_voronoi_inputs`; the only range check is in the core (`voronoi_2d.h:166`, `n_sites < 1` throws), which runs after the scan. So a negative count does reach the multiplication.
  - Is there a safe path for small negatives? Yes: n_sites = -1 and -1073741824 give `n*2 <= 0`, the scan is skipped and the core returns "n_sites must be >= 1". Only counts at or below -1073741825 wrap to a large positive scan length, and that crashes.
  - Measured what it says? A correct check would return SCS_ERROR_INVALID_ARGUMENT for every negative count, as it does for -1. The crash comes from the scan, not the harness: ASan places the bad read in `validate_finite_doubles`.
  - The large positive half (n_sites > INT_MAX/2 wraps negative and skips the NaN check) is true by reading, but needs a real buffer of more than 16 GB; not run.
  - Severity: a crash on a public C API call with a bad count, comparable to the rubric's "unchecked null handle" example for P1. R and Python pass real lengths, so only direct C callers can reach it. I keep P1; P2 would also be defensible because the counts are absurd.
- **Independent check:** `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/copilot/scp003_voronoi_overflow.cpp`, built with `$CXX_HELPER --capi --nomain` and with `--asan`; output in `.../work/copilot/scp003_output.txt`. Deciding lines:
  - `n_sites=-1` gives `rc=1 err=[voronoi_cells_2d: n_sites must be >= 1 (got -1).]`
  - `n_sites=-1073741825` gives `exit=139`; `n_sites=-2000000000` gives `exit=139`
  - ASan: `ERROR: AddressSanitizer: stack-overflow ... in (anonymous namespace)::validate_finite_doubles(double const*, int, char const*, char*, int)+0x44` (a read off the end of a 4-element stack array).
- **Differences from the report:** none of substance. The report gives -1073741825 as the example; every count from -1073741825 down to INT_MIN + 1 behaves the same, and INT_MIN wraps to 0 and is handled. UBSan in the ASan build did not print a signed-overflow message (the library is built with `-fsanitize=undefined`, but no message appeared before the crash).
- **Duplicates and related:** S03b-002 (P1) states the same root cause (`validate_finite_doubles` trusts a count built by multiplication) for the other C API sites; S03a-009 (P2) lists further `n * 2` sites in slice 3a. SCP-003 is the Voronoi instance. The `n_vertices * 2` overflow mentioned in stage_03a_helpers_geometry.md line 119 is related (ID not looked up).
- **Note for the fix plan:** make `validate_finite_doubles` (or each caller) reject counts below 1 or above INT_MAX/2 before multiplying, and fix all sites from S03b-002 and S03a-009 together.

### SCP-004 [P1] Random voter coordinates are drawn in compiler-dependent order
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/socialchoicelab/aggregation/profile_generators.h:71 (`uniform_spatial_profile`) and :112 (`gaussian_spatial_profile`), `voter_ideals.emplace_back(x_dist(prng.engine()), y_dist(prng.engine()));`. Same lines as the report.
- **How I tried to refute it:**
  - Allowed or decided? Q4 decides that the same seed must give the same draws on every platform. Its Implies list says `profile_generators.h:65-151` should draw only through `PRNG` methods, but that change alone does not fix this: `scs_api.cpp:2779` and :2836 already use `prng.uniform_real` and `prng.normal` and have the same two-draws-in-one-call pattern. So the evaluation order is an additional instance under rubric owner decision 1, not decided work.
  - Does the order matter? Yes. With seed 12345, 25 voters and an asymmetric box, the generator matches the x-first order exactly; the y-first order gives a different first voter and 12 of 25 different rankings.
  - Is the order really unspecified? Yes: C++ leaves the order of evaluation of function arguments unsequenced relative to each other ([expr.call]). CI builds on ubuntu-latest (GCC by default) and macos-latest (Apple clang), per `.github/workflows/ci.yml:48`. Only Apple clang is installed here (`gcc` is clang), so the GCC order was not observed.
  - Is it live today? Partly latent: `std::uniform_real_distribution` and `std::normal_distribution` already make seeded results platform-dependent, which Q4 decides to replace. Once that is done, this order bug would still break the Q4 guarantee, so it stays P1 under "answers are rules".
- **Independent check:** `/private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/copilot/scp004_eval_order.cpp`, built with `$CXX_HELPER --nomain`; output in `.../work/copilot/scp004_output.txt`:
  - `x first: voter0=(-0.284741, 1.702434)` and `y first: voter0=(-0.199115, 1.466963)`
  - `generator vs x-first: 0 of 25 rankings differ`
  - `generator vs y-first: 12 of 25 rankings differ`
- **Differences from the report:** the report says x and y draws are "swapped". With different ranges (uniform) or the same distribution parameters applied to different engine outputs, the coordinates are not a simple swap: both coordinates take different values. The effect is the same (different voters for the same seed).
- **Duplicates and related:** S03b-005 (P1) is the same pattern in the C API (`scs_api.cpp:2779`, :2836, alternative draws); stage_02c_aggregation.md:72 cites SCP-004. SCP-004 states the cause for the core generators; S03b-005 is the C API instance. Both fall under the Q4 RNG work.
- **Note for the fix plan:** in the Q4 RNG work, draw x and y into named locals before `emplace_back` at all four sites, and add a golden-value test for seeded spatial profiles on macOS and Linux.
