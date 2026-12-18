# Stage 10 check of stage_03h_header_contract.md
Model: Opus   Checked at: cbeb486 (website 03d9c52)   Findings checked: 1

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S03h-001 | P1 | CONFIRMED | P1 | With two equal-weight voters and the default threshold 0.5, A beats B and B beats A in the C API, Python and R. |

### S03h-001 [P1] Header calls 0.5 "simple weighted majority", which lets each side beat the other
- **Verdict:** CONFIRMED
- **Severity after check:** P1
- **Where it is now:** include/scs_api.h:659-660 ("meets or exceeds threshold * (sum of all weights)") and :669-670 ("Use 0.5 for simple weighted majority"), moved from :656-657 and :666-667. The rule itself is in include/socialchoicelab/geometry/majority.h:255 (default `threshold = 0.5`) and :289 (`return x_weight >= threshold * total_weight;`). The wrapper is src/c_api/scs_api.cpp:1300-1350. Python default at python/src/socialchoicelab/_functions.py:571, R default at r/R/functions.R:372 (doc :359-360).
- **How I tried to refute it:**
  - Reachable? The C API wrapper only checks null pointers, n_voters >= 1 and finiteness, then passes `threshold` straight to the C++ function. Python and R pass their default 0.5 unchanged. No earlier check stops an even split.
  - Really wrong? With two voters at (0,0) and (1,0), weights 1 and 1, one voter strictly prefers each point, so each side holds exactly half the weight. A "simple majority" needs more than half (Q6: "more than half the total weight (default, matching winset_2d's floor(n/2)+1)"), so the right answer is 0 in both directions. The unweighted `scs_majority_prefers_2d` with `SCS_MAJORITY_SIMPLE` agrees: 0 and 0. The weighted function returns 1 and 1, so the relation is not asymmetric.
  - Allowed? The C++ doc (majority.h:238-239) says 0.5 reduces to k = ceil(n/2), and the test `WeightedMajority.ThresholdAtExactly50Percent` (tests/unit/test_copeland.cpp:171-184) asserts both directions true, so the author meant "at least half". But Q6's "For reviewers" line says to report "a default that lets exactly half the weight win", and the header's word "simple" contradicts both Q6 and the unweighted function. Q6's Implies list names `scs_weighted_winset_2d` and the winset bindings, not this function, so the finding is an additional instance (rubric rule 1), not DECIDED work.
  - Measured what it says? The split is exactly 1.0 of 2.0 in doubles, so there is no rounding noise. A control with weights 1 and 1.0000001 gives A>B=0, B>A=1, which shows the result flips only at the exact half. A second input of my own, four equal voters split 2 and 2, also gives 1 and 1.
  - As severe as rated? A public function in both languages returns a contradictory preference on ordinary input (any even weight split) with its default argument, and the header labels that default "simple majority". The bindings behave the same, so there is no parity break. The effect is limited to this one function, which no other library code, the app or the website calls (grep found no caller outside tests and bindings). P1 fits.
- **Independent check:** work folder /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s03h_header_contract/.
  - `half.cpp`, built with `$CXX_HELPER --capi --nomain half.cpp half`, run `./half` (output in `half_out.txt`): `rc=0 A>B=1`, `rc=0 B>A=1`, `unequal: A>B=0 B>A=1`, `4 voters 2-2: A>B=1 B>A=1`, `unweighted simple: A>B=0 B>A=0`.
  - `half.py`, run with `$PY -I half.py` (output `half_py_out.txt`): `py default A>B True`, `py default B>A True`, `py unweighted A>B False B>A False`.
  - `half.R`, run with `Rscript half.R` (output `half_R_out.txt`): `R default A>B TRUE`, `R default B>A TRUE`.
- **Differences from the report:** header line numbers moved by 3 (now :659-660 and :669-670). Otherwise none. One point for the fix: Q6 says an explicit threshold means "at least", so after the fix an explicit 0.5 will still let both sides win; the header must then stop calling 0.5 "simple" and point to the sentinel instead.
- **Duplicates and related:** S02b-006 states the root cause (the `>=` rule and 0.5 default in majority.h). S03h-001 is its effect at the C API header and binding defaults. S04b-001 (test asserts the behaviour), S04c-010 and S04e-006 (tests cannot catch it) and the S05c table row are further effects. S06b lists S02b-006 as not caught by tests.
- **Note for the fix plan:** fix S02b-006 in majority.h with Q6's "more than half" sentinel default, then update the C API header, Python and R defaults and docs, and the test at test_copeland.cpp:171 together.
