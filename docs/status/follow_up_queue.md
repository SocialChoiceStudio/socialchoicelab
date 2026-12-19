# Follow-up queue

**Session-sized tasks.** Pick one. Priority and sequencing stay in [ROADMAP.md](ROADMAP.md).

**Rules**

- Do **not** treat this as a second roadmap. When an item ships, delete it here.
- When an item grows past one sitting, stop and put the rest in `ROADMAP.md`.

**Index:** [docs/README.md](../README.md).

---

## Next sitting

- [ ] Before any code fixes: make the check on the Mac (`scripts/pre-push.sh`) run for C++ changes too. It has skipped them since 2026-03-09.
- [ ] Before any code fixes: add a rule to `.cursor/rules/` that code changes are made and tested in a separate copy first, and correct `docs/development/Git_Reference.md`, which says the opposite.
- [ ] Build-verify `app/Dockerfile`.
- [ ] Decide: hosting provider for the web app.
- [ ] Decide: when and how to run the user pilot.
- [ ] Decide: how to handle the 31 scenarios with no status quo point (let users click one, or add real ones from the literature). See `docs/architecture/hosted_mvp_design.md` § "Expanding scenario coverage".
- [ ] `scripts/check-all.sh` keeps an `SCS_LIB_PATH` that is already set. Run from a worktree with `SCS_LIB_PATH` pointing at the main checkout, it tests R and Python against the main checkout's library, not the worktree's. Make it warn or fail when `SCS_LIB_PATH` is outside the repo being checked.
- [ ] Winset errors differ between bindings: Python raises `scs_winset_2d failed: <message>`, R shows `<message>` only. Make them identical (R/Python parity).
- [ ] Decide: Python error type for C functions that return a pointer. 17 C API functions return a pointer and report failure only through the message buffer, so Python raises the general `SCSError` for every failure in them, while functions that return a code raise the matching subclass (for example `SCSInvalidArgumentError` for an unregistered stream name in a draw). One of the 17 is `scs_competition_run`, which the website calls. Fixing this means changing those 17 functions in the C API and checking the website. Found while fixing F01 (2026-12-19).
- [ ] Six R help files in `r/man/` no longer match the roxygen comments they are generated from, so the next `roxygen2::roxygenise()` run changes them: `CompetitionTrace.Rd`, `animate_competition_canvas.Rd`, `level_set_polygon_2d.Rd`, `load_competition_canvas.Rd`, `save_competition_canvas.Rd`, `make_dist_config.Rd`. Regenerate them and commit them on their own. Found while fixing F01 (2026-12-19).
- [ ] The committed R pkgdown site (`r/docs/`) was built at version 0.2.0, so every rebuild changes about 95 pages to 0.3.0. Rebuild and commit it once, on its own.
- [ ] Token efficiency: trim `docs/status/WHERE_WE_ARE.md` (445 lines, mostly session logs back to Feb) to the current snapshot and known issues; move old session logs to `docs/status/archive/`.
- [ ] Token efficiency: reduce overlap between the status docs (WHERE_WE_ARE, `.cursor/HANDOFF.md`, ROADMAP, this file, CHANGELOG) so one question needs one file.
- [ ] Token efficiency: add a Claude Code `.claude/settings.json` that blocks reads of what `.cursorignore` hides (`old_codebases/`, `docs/site/`, `r/docs/`, vendored `three.min.js`) and of `.env` / `.github_token`.

## Not a short task

Leave these for a planned block: yolk algorithm replacement, the Heart boundary, Characteristics of Voting Rules, per-run position re-randomization, PrefLib import, correcting the paper draft's Fishburn sentence, and giving the finished-but-unreleased work its own release number.
