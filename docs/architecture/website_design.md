# Website design: stack, features and limits

**Status:** decided by the owner on 2026-12-31. The limits are provisional until they
are tested on the real host. Nothing in this file is built yet, except where the
section "What exists today" says so.

The website is the project `socialchoicestudiowebsite` (a separate folder and a
separate GitHub repository). It is the web front end of SocialChoiceLab. It does not
reimplement any calculation: every number comes from the `socialchoicelab` Python
package, and every picture is drawn by the library's own browser files.

This file does not decide the future of the Shiny for Python app in `app/`. That
question is open (see "Open questions").

## The stack

1. **Server: FastAPI with pydantic.** The server checks each request, calls the
   installed `socialchoicelab` Python package, and returns JSON.
2. **Worker processes that can be stopped.** Each calculation runs in a separate
   process with a hard time limit. The C library cannot stop a calculation once it
   has started, so stopping the process is the only reliable limit. There is no
   separate job queue (such as Celery) at the start; a pool of worker processes
   inside the one container is used until traffic shows a need for more.
3. **Browser app: TypeScript, built with Vite, with Svelte for the forms.** The
   pictures are drawn by the library's files: `scs_canvas_core.js`,
   `spatial_voting_canvas.js`, `competition_canvas.js` and
   `utility_surface_canvas.js`. The website serves the copies that the installed
   package holds; it keeps no copy of its own.
4. **One container.** It builds the C library with the recipe that `app/Dockerfile`
   uses, installs the Python package, and serves both the API and the built browser
   app. The host is not chosen yet; any host that runs a container will do.

## Why this stack (review of 2026-12-31)

The review read the website's code, the Shiny app, the Python package, the browser
drawing files and the C library, timed real runs, and checked official documentation.

- **The library already does the hard part.** The Python package computes everything
  and produces plain JSON. The drawing files are plain JavaScript with no framework,
  and the R and Python copies are identical. Any page can load them.
- **Shiny for Python was not chosen as the website.** Posit's documentation states
  that a synchronous calculation blocks the Python process, so one long winset would
  make every other visitor wait; Posit's own advice for that case is a pool of
  processes. Shiny also cannot use the drawing files directly: the app in `app/`
  places a whole generated page inside a frame, which makes clicking on the picture
  (for example to place a voter) hard.
- **Running the library inside the visitor's browser (WebAssembly) was not chosen.**
  Pyodide does not ship CGAL, GMP or MPFR, and no official CGAL statement on browser
  builds was found. An Emscripten maintainer states that WebAssembly cannot change
  floating-point rounding modes, which CGAL's exact kernel relies on. The risk is
  wrong results. OpenSCAD has a working browser build of CGAL, so the option can be
  looked at again later.

## Measured times

One processor core of the owner's Mac, 2026-12-31, library built on 2026-12-24. A
hosted server will be slower by an amount that has not been measured.

| Calculation | Size | Time |
|---|---|---|
| Competition run | 1,001 voters, 5 candidates, 200 rounds | 0.07 s |
| Competition run | 10,000 voters, 8 candidates, 500 rounds | 1.9 s |
| Competition run | 100,000 voters, 12 candidates, 1,000 rounds | 46 s |
| Competition experiment | 100 runs of 1,001 voters, 4 candidates, 200 rounds | 6.7 s |
| Winset (`winset_2d`) | 31 voters | 0.8 s |
| Winset | 51 voters | 3.4 s |
| Winset | 101 voters | 25 s |
| Core (`core_2d`) | 11 voters | 0.4 s |
| Core | 101 voters | stopped at 45 s, unfinished |
| Uncovered set boundary | 101 voters | 0.1 s |
| Animation with winset, indifference curves and Voronoi regions | 21 voters, 30 rounds | 7.3 s |
| Profile and Borda scores | 100,000 voters, 10 alternatives | 0.02 s |

## Features, in build order

1. **Spatial voting explorer (2D).**
   - Voters and alternatives: typed in, clicked onto the picture, loaded from a
     bundled scenario, or drawn at random (uniform or Gaussian, with a seed).
   - Distance: Euclidean, Manhattan, Chebyshev or Minkowski, with salience weights.
     Loss: linear, quadratic or Gaussian.
   - Layers: winset of the status quo (simple majority, supermajority, weighted
     voters, veto players), Pareto set, indifference curves, preferred regions,
     uncovered set, core, centroid, marginal median.
   - Results panel: Condorcet winner, Copeland scores, the pairwise majority table.
   - Export of the picture as a self-contained HTML file.
2. **Candidate competition (1D and 2D).**
   - Any number of candidates up to the limit, each with a strategy (Sticker,
     Hunter, Aggregator, Predator), a start position and a heading.
   - Step rule, boundary rule, seat rule (plurality or Hare largest remainder), seat
     count, objective, and the three stopping rules.
   - The library's animation player, with its optional winset, indifference curve
     and Voronoi overlays.
   - Save and load of a run as a `.scsview` file.
3. **Voting rules on a profile.**
   - Profile built from the voters and alternatives of feature 1, drawn at random
     (impartial culture, uniform spatial, Gaussian spatial), or typed as a utility
     table.
   - Plurality, Borda, anti-plurality, a custom scoring rule and approval voting,
     with scores, winners and rankings.
   - Pareto set, Condorcet winner, and the consistency checks.
4. **Competition experiments.** Many runs of one competition setup from one master
   seed, with the per-run summary table the library returns, and a CSV download.
5. **Utility surface.** The 3D picture of one voter's utility, for any distance and
   loss setting.

**Left out:**

- The Yolk, because R and Python cannot call it yet (fix package F42, owner question
  Q23).
- The Heart, because the library only approximates it.
- Accounts and saved projects on the server. A visitor keeps work by downloading a
  file.

## Limits (provisional)

To be tested on the real host before they are fixed.

| Feature | Limit | Measured time at the limit |
|---|---|---|
| Competition run | 10,000 voters, 12 candidates, 500 rounds | about 2 s |
| Competition experiment | runs x voters x rounds up to 20 million | about 7 s |
| Winset, and layers built from it | 50 voters | about 3.5 s |
| Core | 25 voters | not measured at 25 voters |
| Animation overlays | the library's own time estimate (`winset_max_seconds`), capped at 20 s | 7 s for 21 voters and 30 rounds |
| Voting rules | 100,000 voters, 20 alternatives | under 0.1 s |
| Uncovered set, hull, centroid, median | 5,000 voters | not measured at 5,000 voters |
| Any request | hard stop at 30 s | |
| Request size | 2 MB | |

- A request above a limit is refused before any calculation starts, with a message
  that states the limit and the value entered.
- Only as many calculations run at once as the server has processor cores. A further
  request waits briefly and then gets a "busy, try again" message.

## Rules for the browser app (from the October 2026 review)

The review found three faults in the plain JavaScript page of March 2026. The owner
decided on 2026-12-31 not to repair that page, because the browser app of this design
replaces it. The browser app must meet these rules instead:

1. **A refused request is shown in words** (finding S08-002). The server answers a
   refused request with a list; each item names the field (`loc`), says what was
   wrong (`msg`) and states the value entered (`input`). The page shows one sentence
   per item, next to the field it names. It never shows "[object Object]". An answer
   that is not JSON is shown as "server error" with its status number (the page half
   of finding S08-009).
2. **The page checks a form before sending it** (finding S08-022). An empty number
   box is an error that names the box; it is never sent as 0. A seed is a whole
   number from 0 to 2^53 - 1, the range the library accepts and the largest whole
   number JavaScript holds exactly. An empty heading is sent as "no heading", never
   as a heading of (0, 0).
3. **The reason a run ended is shown in words,** not as the library's code
   (`max_rounds`, `converged`, `cycle_detected`, `no_improvement_window`) (finding
   S08-024). What the page labels "final vote shares" follows the answer to owner
   question Q34.

## What exists today

The website folder holds a first slice from March 2026: a FastAPI app with one
endpoint (`POST /api/competition/run`, one 2D competition run), pydantic request
checks (5,000 voters, 500 rounds, 12 candidates), and a plain JavaScript page whose
form is fixed at two candidates. It finds the library through a search-path trick,
builds the animation data itself, and loads `competition_canvas.js` without
`scs_canvas_core.js`. Fix package F61 of the October 2026 review moves this code onto
the installed library.

## Open questions

- **The future of the Shiny for Python app in `app/`.** The owner has made no
  decision. Feature 1 covers the app's one workflow.
- **Who can reach the website** (owner question Q49) and the final limits (Q50).
- **The host.**
- Fix packages F61 and F76 were written before this decision, and the parts of them
  that edit the plain JavaScript page will change shape. Fix package F27 was settled
  on 2026-12-31: its two server findings (S08-009, S08-023) were fixed in the
  server, and its three page findings became the section "Rules for the browser
  app".
