# Follow-up queue

**Session-sized tasks.** Pick one. Priority and sequencing stay in [ROADMAP.md](ROADMAP.md).

**Rules**

- Do **not** treat this as a second roadmap. When an item ships, delete it here.
- When an item grows past one sitting, stop and put the rest in `ROADMAP.md`.

**Index:** [docs/README.md](../README.md).

---

## Next sitting

- [ ] Build-verify `app/Dockerfile`.
- [ ] Demo `r/competition_2D_demo_3Cand.R` line 20 calls `make_voter_sampler("uniform", lo = -.75, .75)`. The unnamed `.75` goes to `mean`, so `hi` stays 1 and the voters are drawn from -0.75 to 1 instead of -0.75 to 0.75. Write `hi = .75`. Seen during F17; it only changes that demo's picture.
- [ ] Return shapes still follow each language's habits (seen during F19, not changed there). No Condorcet winner is `NA` in R and `None` in Python (`condorcet_winner_2d`, `condorcet_winner_profile`); a point (`centroid_2d`, `marginal_median_2d`, `geometric_mean_2d`) is a named list `list(x, y)` in R and a tuple in Python; `dims()` is a named list in R and a tuple in Python. A script moved between the languages stops with an error at that line; it does not compute a wrong number. Decide whether these stay as language habits or get one shape.
- [ ] The generated sites under `r/docs/`, `r/inst/doc/` and `docs/site/` still show the argument names from before F19 (and F17). Rebuild them when the fix packages that rename things are done.
- [ ] Decide: hosting provider for the web app.
- [ ] Decide: when and how to run the user pilot.
- [ ] Decide: how to handle the 31 scenarios with no status quo point (let users click one, or add real ones from the literature). See `docs/architecture/hosted_mvp_design.md` § "Expanding scenario coverage".
- [ ] Winset errors differ between bindings: Python raises `scs_winset_2d failed: <message>`, R shows `<message>` only. Make them identical (R/Python parity).
- [ ] Decide: Python error type for C functions that return a pointer. 17 C API functions return a pointer and report failure only through the message buffer, so Python raises the general `SCSError` for every failure in them, while functions that return a code raise the matching subclass (for example `SCSInvalidArgumentError` for an unregistered stream name in a draw). One of the 17 is `scs_competition_run`, which the website calls. Fixing this means changing those 17 functions in the C API and checking the website. Found while fixing F01 (2026-12-19).
- [ ] `core_2d` misses a core that is neither the Yolk centre nor a voter ideal point. With an even number of voters this happens: voters (0,0), (2,2), (0,2), (3,−1) have the core (1,1) under simple majority, but the Yolk centre is about (1.162, 0.838), so `core_2d` returns no core. Before F04 it also missed it (it tried the voter mean, (1.25, 0.75)). Documented in `core.h`. Found while fixing F04 (2026-12-19).
- [ ] Stored competition rounds no longer keep per-voter data. Since F07 a trace round keeps only each competitor's votes, seats and shares; voter rankings, supporter lists and supporters' points are dropped after the round is computed (`CompetitionRoundStepResult::feedback` has them for the current round). Add back what a feature needs when it needs it, for example one number per voter per round (the competitor that voter supported, about 10 MB per run at the website's limits) to colour voters by party in the animation. Once the Q7 answer is built (random tie-breaks between equally close competitors), this cannot be recomputed from positions, so it has to be stored during the run. Recorded while fixing F07 (2026-12-20).
- [ ] The competition animation cannot check that the voters it is given are the voters of the run. `animate_competition_canvas(trace, voters = ...)` draws any voters and uses them for indifference curves and winsets, because a trace does not store the voters of its run (review finding S06d-009, left by F21). A user who passes other voters by mistake gets a picture that does not belong to the run, with no message. Storing the voters in the trace would allow the check and would let `voters` be left out.
- [ ] The 3D utility surface draws a non-finite grid value at height 0 (`utility_surface_canvas.js`, review finding S07c-007, left by F21). Such a value can only come from a loss function that returns a non-finite utility, so ordinary use does not reach it. Refuse non-finite utilities in `plot_utility_surface` in R and Python when S07b-010 is fixed.
- [ ] Token efficiency: trim `docs/status/WHERE_WE_ARE.md` (445 lines, mostly session logs back to Feb) to the current snapshot and known issues; move old session logs to `docs/status/archive/`.
- [ ] Token efficiency: reduce overlap between the status docs (WHERE_WE_ARE, `.cursor/HANDOFF.md`, ROADMAP, this file, CHANGELOG) so one question needs one file.
- [ ] Token efficiency: add a Claude Code `.claude/settings.json` that blocks reads of what `.cursorignore` hides (`old_codebases/`, `docs/site/`, `r/docs/`, vendored `three.min.js`) and of `.env` / `.github_token`.

## Not a short task

Leave these for a planned block: the Heart boundary, Characteristics of Voting Rules, per-run position re-randomization, PrefLib import, correcting the paper draft's Fishburn sentence, and giving the finished-but-unreleased work its own release number.
