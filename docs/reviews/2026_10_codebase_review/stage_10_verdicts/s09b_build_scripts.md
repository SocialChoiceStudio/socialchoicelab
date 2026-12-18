# Stage 10 check of stage_09b_build_scripts.md
Model: Sonnet   Checked at: cbeb486 (website 03d9c52)   Findings checked: 1

| ID | Rated | Verdict | Severity after check | One line |
|---|---|---|---|---|
| S09b-001 | P1 | CONFIRMED_SEVERITY_CHANGED | P2 | The hook does delete untracked and edited files in r/docs and docs/site, but only generated output is normally there. |

### S09b-001 [P1] Pre-push hook deletes uncommitted files under `r/docs` and `docs/site`
- **Verdict:** CONFIRMED_SEVERITY_CHANGED
- **Severity after check:** P2
- **Where it is now:** scripts/pre-push.sh:58 (`git restore r/docs docs/site`) and :59 (`git clean -fdq -- r/docs docs/site`). Same lines as reported.
- **How I tried to refute it:**
  - Reachable: the hook runs check-all.sh when the push touches r/ or python/ (line 30), then reaches lines 58-59 only if checks pass. Reachable on ordinary pushes.
  - Ignored? `git check-ignore` shows neither folder is ignored, and 287 tracked files sit there, so git clean does remove untracked files.
  - Harm: check-all.sh step 7 runs `mkdocs build --strict` for docs/mkdocs.yml with no site_dir set, so the default docs/site is emptied by mkdocs itself before the hook runs. The loss from the hook is mainly r/docs (pkgdown does not normally delete unknown files). Both folders hold generated output; the script comment (lines 51-55) states the behaviour.
  - Only a hand-made file in r/docs, or an unstaged hand edit to a tracked page there, is lost for good.
- **Independent check:** own scratch repo in /private/tmp/claude-501/s/655019594056/scratchpad/stage10/work/s09b_build_scripts/t. I ran the two commands after an unstaged edit and two untracked files. Output: the untracked files were gone, and a.html was back to its committed text "a" (see out.txt).
- **Differences from the report:** severity too high. The report says "plausible"; the mechanism is certain. The docs/site half is largely redundant with mkdocs cleaning that folder.
- **Duplicates and related:** S09b-017 (gates rewrite tracked generated docs) is a related effect.
- **Note for the fix plan:** make the hook refuse to push, or skip the restore, when these folders have uncommitted changes; drop the git clean line.
