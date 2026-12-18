# Stage 10 check of stage_09c_docs_design.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 1

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S09c-001 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | The example calls three functions that do not exist and a yolk key both bindings reject; it is a design document, so P2. |

### S09c-001 [P1] The R and Python overlay example calls functions that do not exist and passes a yolk overlay that both bindings reject
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** docs/architecture/canvas_overlay_schema.md:151-153 (R) and :164-166 (Python); rejection at r/R/competition_canvas.R:63 and python/src/socialchoicelab/plots.py:312-316
- **How I tried to refute it:**
  - Searched the whole source copy for compute_centroid, compute_yolk and compute_pareto_set: they appear only in this document.
  - Checked that the Python package has none of the three names (hasattr is False for all three).
  - Read both serialisers: an unknown key such as yolk is refused (R stop, Python ValueError). Q14 says yolk stays unbound, so this part is decided work.
  - Checked reach: the example is in docs/architecture, a design document, not a user guide or the R or Python reference docs. The rubric treats a wrong document the user may follow as P2, not P1.
- **Independent check:** by reading, plus /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s09c_docs_design/t.py (output in out.txt): hasattr lines print False False False. Python refused the yolk key: ValueError Unknown overlay key yolk, valid keys centroid, geometric_mean, marginal_median, pareto_set.
- **Differences from the report:** The defect is real as described. The P1 rating is too high because the example sits in an architecture document that also marks these overlays as planned (its own implementation order, lines 238-239).
- **Duplicates and related:** S09c-002 (same vocabulary problem in the toggle table), S07d (the entry on yolk in canvas_overlay_schema.md, line 85 of stage_07d_competition_js.md), Q14.
- **Note for the fix plan:** Rewrite the example with centroid_2d, marginal_median_2d, convex_hull_2d and drop the yolk line.
