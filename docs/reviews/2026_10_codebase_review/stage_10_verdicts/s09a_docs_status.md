# Stage 10 check of stage_09a_docs_status.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 3

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S09a-001 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | README line 20 names minimax, monotonicity, strategy-proofness; none exist in code. Wording is a documentation error. |
| S09a-002 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | README line 25 call raises TypeError; corrected call runs. |
| S09a-003 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | README line 29 raises AttributeError; ws.is_empty() works. |

### S09a-001 [P1] Root README claims simulations and rule properties the code does not have
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** README.md:20 (unchanged)
- **How I tried to refute it:**
  - Searched include, src, python/src, r/R for minimax, strategy-proof, monotonicity. Only include/socialchoicelab/geometry/yolk.h matches (the Yolk solver, not a voting rule). No rule or test exists.
  - Checked whether the claim is allowed as future work. The owner question Q54 asks exactly this and is unanswered, so the intent is open. The factual mismatch stands either way.
  - Checked the rules that do exist: plurality, antiplurality, Borda, approval, Copeland, Condorcet are in the Python package. So "others" and part of the list are true.
- **Independent check:** by reading, README.md:20 and the grep above (only yolk.h matched).
- **Differences from the report:** Severity. The rubric puts docs claims at P3 and says answer-contradicting docs are usually P1; no answered question covers this one (Q54 is open), and no user-run code fails. P2 fits.
- **Duplicates and related:** Q54; the yolk and heart wording is covered by Q1 and Q14.
- **Note for the fix plan:** Wait for the Q54 answer, then edit README.md:20.

### S09a-002 [P1] Python README example calls `majority_prefers_2d` with the wrong arguments
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** python/README.md:25; signature at python/src/socialchoicelab/_functions.py:516
- **How I tried to refute it:**
  - Ran the README line with the installed library: TypeError, missing 'point_b_y' and 'voter_ideals_xy'.
  - Checked for another export with the README's signature. __init__.py exports only the four-scalar function.
  - Ran the corrected call (a[0], a[1], sq[0], sq[1], voters): returns False.
- **Independent check:** /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s09a_docs_status/t.py, run with $PY -I. Output: "TypeError majority_prefers_2d() missing 2 required positional arguments".
- **Differences from the report:** Severity only. It is a documentation error in a quick-start example, with a one-line fix and a clear error message.
- **Duplicates and related:** S09a-003 (same README block).
- **Note for the fix plan:** Fix both README lines together and consider running the README examples as a test.

### S09a-003 [P1] Python README calls `scl.winset_is_empty`, which does not exist
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** python/README.md:29
- **How I tried to refute it:**
  - Ran the line: AttributeError, module has no attribute 'winset_is_empty'.
  - Searched python/src for a definition or export. Only the C declaration in _loader.py:436 and a local variable in service.py match.
  - Ran ws.is_empty() on the winset: works (returns False).
- **Independent check:** same script t.py; output "AttributeError module 'socialchoicelab' has no attribute 'winset_is_empty'".
- **Differences from the report:** Severity only.
- **Duplicates and related:** S09a-002.
- **Note for the fix plan:** Replace with ws.is_empty().
