# SocialChoiceLab Documentation

This file is the single entry point for project documentation.

## Start here

1. **Planned work, in order:** [`docs/status/ROADMAP.md`](status/ROADMAP.md). Only that file holds the prioritized list.
2. **What shipped:** [`CHANGELOG.md`](../CHANGELOG.md) at the repo root.
3. **How the code is designed:** the files in `docs/architecture/`.

## Source-of-Truth Ownership

| What you need | Where to look |
|---------------|---------------|
| Ordered plan / prioritized next work | `docs/status/ROADMAP.md` |
| Architecture intent | `docs/architecture/design_document.md` |
| Geometry services design (CGAL 2D, winsets, Yolk, Heart, etc.) | `docs/architecture/geometry_design.md` |
| Aggregation design (profiles, voting rules, Pareto, Condorcet) | `docs/architecture/aggregation_design.md` |
| C API design and contracts | `docs/architecture/c_api_design.md` |
| Competition layer (Layer 7) design | `docs/architecture/competition_design.md` |
| StreamManager design & rules | `docs/architecture/stream_manager_design.md` |
| Indifference (level-set) API spec | `docs/architecture/indifference_design.md` |
| Nontechnical-release MVP workflow scope | `docs/architecture/nontechnical_mvp_design.md` |
| Nontechnical-release application service layer | `docs/architecture/application_service_layer.md` |
| Nontechnical-release hosted Shiny for Python MVP | `docs/architecture/hosted_mvp_design.md` |
| Visualization layer design (color system, layer stack, theme decisions) | `docs/development/visualization_design.md` |
| Code style, build, test | `docs/development/development.md` |
| Setup on new or synced machine | `docs/development/setup_checklist.md` |
| How to contribute | `CONTRIBUTING.md` (project root) |
| Security and vulnerability reporting | `SECURITY.md` (project root) |
| Release history | `CHANGELOG.md` (project root) |

If two docs disagree, use this order:

1. **`CHANGELOG.md`**: facts about what was released.
2. **`docs/status/ROADMAP.md`**: order and priorities for planned work.
3. **`docs/architecture/`**: technical contracts and design intent for code.

## Documentation Layout

Project root: `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md` (standard open-source hygiene).

```
docs/
├── README.md                              ← you are here (master index)
├── status/
│   └── ROADMAP.md                         ← ordered prioritized plan (main list)
├── architecture/
│   ├── design_document.md                 ← living system architecture
│   ├── geometry_design.md                 ← CGAL 2D geometry API and kernel policy
│   ├── aggregation_design.md              ← profiles, voting rules, aggregation properties
│   ├── c_api_design.md                    ← stable C ABI design and contracts
│   ├── competition_design.md              ← Layer 7 competition engine design
│   ├── stream_manager_design.md           ← RNG single-owner policy and rules
│   ├── indifference_design.md             ← level-set API spec (Layer 2)
│   ├── nontechnical_mvp_design.md         ← first nontechnical-release workflow scope
│   ├── application_service_layer.md       ← serializable service layer over the C API/canvas
│   └── hosted_mvp_design.md               ← hosted Shiny for Python app status
└── development/
    ├── development.md                     ← code style, build, lint, test instructions
    ├── setup_checklist.md                 ← new or synced machine: prerequisites, build, test
    └── visualization_design.md            ← color system, layer stack, theme decisions
```

## Where to Put a New Doc

Choose the subdirectory by the doc's purpose:

| Subdirectory | Put docs here when … | Examples |
|---|---|---|
| `status/` | The ordered plan. Prioritized "what next" belongs in `ROADMAP.md` only. | `ROADMAP.md` |
| `architecture/` | The doc records a *design decision* that governs how code is written going forward. Should be stable once adopted. | `design_document.md`, `stream_manager_design.md` |
| `development/` | The doc is a *how-to* for working on the project: style guide, tools. | `development.md`, `setup_checklist.md` |
| project root | Standard open-source hygiene files that GitHub renders prominently. | `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md` |

**Naming:** All docs in `docs/` use `snake_case.md` (except `README.md` files). Root hygiene docs use `ALL_CAPS.md`. See the full convention in [`docs/development/development.md`](development/development.md) § File Naming Conventions.

**Single source of truth:** Before creating a new doc, check whether the content belongs in an existing file. Prefer adding a section to an existing doc over creating a new one, especially in `status/` and `architecture/`.

## Update Rules

For each completed development item:

1. Update **`docs/status/ROADMAP.md`** if priorities or ordering changed.
2. Record shipped behavior in **`CHANGELOG.md`**.

When **adding new docs**, add them to this index. Prefer a single source of truth; avoid duplicating the same list or content in multiple files.
