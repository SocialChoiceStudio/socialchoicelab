# test_competition_canvas_voronoi.R — Unit tests for animate_competition_canvas Voronoi feature.

# Reuse the same 2D trace fixture as winset tests.
.ws_trace_2d <- function() {
  competition_run(
    competitor_positions = c(0.0, 0.0, 2.0, 0.0),
    strategy_kinds       = c("sticker", "sticker"),
    voter_ideals         = c(-0.5, 0.0, 0.0, 0.2, 1.8, 0.1),
    dist_config          = make_dist_config(),
    engine_config        = make_competition_engine_config(
      seat_count = 1L,
      seat_rule  = "plurality_top_k",
      max_rounds = 2L,
      step_config = make_competition_step_config(
        kind = "fixed", fixed_step_size = 0.5
      )
    )
  )
}

test_that("compute_voronoi = FALSE leaves voronoi_cells absent from payload", {
  skip_without_lib()
  trace <- .ws_trace_2d()
  w <- animate_competition_canvas(trace)
  expect_false("voronoi_cells" %in% names(w$x))
})

test_that("compute_voronoi = TRUE produces correctly shaped voronoi payload", {
  skip_without_lib()
  trace <- .ws_trace_2d()
  w <- animate_competition_canvas(trace, compute_voronoi = TRUE)
  d <- trace$dims()
  n_frames   <- d$n_rounds + 1L
  n_comp     <- d$n_competitors

  expect_true("overlays_frames" %in% names(w$x))
  expect_false("voronoi_cells" %in% names(w$x))
  frame_overlays <- w$x$overlays_frames
  expect_length(frame_overlays, n_frames)

  for (f in seq_len(n_frames)) {
    canonical_entries <- frame_overlays[[f]]$candidate_regions
    expect_length(canonical_entries, n_comp)
    for (entry in canonical_entries) {
      expect_true("polygons" %in% names(entry))
      expect_true("candidate" %in% names(entry))
      expect_gte(length(entry$polygons), 1L)
      expect_gte(entry$candidate, 0L)
      expect_lt(entry$candidate, n_comp)
    }
  }
})

test_that("compute_voronoi = TRUE raises when the trace itself ran non-Euclidean", {
  # compute_voronoi must check the trace's own metric, not just an explicit
  # voronoi_dist_config override. A trace run under Manhattan distance must
  # raise a clear error naming that metric even with no override supplied.
  skip_without_lib()
  trace <- competition_run(
    competitor_positions = c(0.0, 0.0, 2.0, 0.0),
    strategy_kinds       = c("sticker", "sticker"),
    voter_ideals         = c(-0.5, 0.0, 0.0, 0.2, 1.8, 0.1),
    dist_config          = make_dist_config(distance_type = "manhattan"),
    engine_config        = make_competition_engine_config(
      seat_count = 1L,
      seat_rule  = "plurality_top_k",
      max_rounds = 2L,
      step_config = make_competition_step_config(
        kind = "fixed", fixed_step_size = 0.5
      )
    )
  )
  expect_error(
    animate_competition_canvas(trace, compute_voronoi = TRUE),
    "manhattan"
  )
})

test_that("compute_ic defaults to the trace's own (non-Euclidean) metric without error", {
  skip_without_lib()
  trace <- competition_run(
    competitor_positions = c(0.0, 0.0, 2.0, 0.0),
    strategy_kinds       = c("sticker", "sticker"),
    voter_ideals         = c(-0.5, 0.0, 0.0, 0.2, 1.8, 0.1),
    dist_config          = make_dist_config(distance_type = "manhattan"),
    engine_config        = make_competition_engine_config(
      seat_count = 1L,
      seat_rule  = "plurality_top_k",
      max_rounds = 2L,
      step_config = make_competition_step_config(
        kind = "fixed", fixed_step_size = 0.5
      )
    )
  )
  w <- animate_competition_canvas(
    trace,
    voters    = c(-0.5, 0.0, 0.0, 0.2, 1.8, 0.1),
    compute_ic = TRUE
  )
  expect_true("overlays_frames" %in% names(w$x))
  expect_true("indifference_curves" %in% names(w$x$overlays_frames[[1]]))
})

test_that("compute_voronoi = TRUE with non-Euclidean voronoi_dist_config raises", {
  skip_without_lib()
  trace <- .ws_trace_2d()
  expect_error(
    animate_competition_canvas(
      trace,
      compute_voronoi     = TRUE,
      voronoi_dist_config = make_dist_config(distance_type = "manhattan")
    ),
    "Euclidean"
  )
  expect_error(
    animate_competition_canvas(
      trace,
      compute_voronoi     = TRUE,
      voronoi_dist_config = make_dist_config(salience_weights = c(2, 1))
    ),
    "Euclidean"
  )
})

# --- Every competitor gets a region (review finding S02b-004) ----------------
#
# Competitors at (0,0), (2,0), (0,2), with voters placed so the canvas box is a
# square [lo, hi]^2. The dividing line between competitors 1 and 2 is y = x.
# It passes through the box corners (lo,lo) and (hi,hi) and through (1,1),
# where the other two dividing lines (x = 1 and y = 1) meet. Before the fix the
# regions of competitors 1 and 2 were missing from the payload.

# A ring is a matrix with one row per point (review package F23).
.ring_area <- function(ring) {
  n <- nrow(ring)
  twice <- 0
  for (i in seq_len(n)) {
    a <- ring[i, ]
    b <- ring[if (i == n) 1L else i + 1L, ]
    twice <- twice + a[[1]] * b[[2]] - b[[1]] * a[[2]]
  }
  twice / 2
}

.expect_vertex_set <- function(ring, expected) {
  expect_identical(nrow(ring), length(expected))
  for (e in expected) {
    hits <- sum(abs(ring[, 1L] - e[1]) <= 1e-12 & abs(ring[, 2L] - e[2]) <= 1e-12)
    expect_identical(
      hits, 1L,
      info = sprintf("vertex (%g, %g) should appear exactly once", e[1], e[2])
    )
  }
}

test_that("every competitor gets a Voronoi region when a dividing line hits a corner", {
  skip_without_lib()
  corner_voters <- c(0.2, 0.2, 1.5, 0.1, 0.1, 1.5)
  trace <- competition_run(
    competitor_positions = c(0.0, 0.0, 2.0, 0.0, 0.0, 2.0),
    strategy_kinds       = c("sticker", "sticker", "sticker"),
    voter_ideals         = corner_voters,
    dist_config          = make_dist_config(),
    engine_config        = make_competition_engine_config(
      seat_count = 1L,
      seat_rule  = "plurality_top_k",
      max_rounds = 2L,
      step_config = make_competition_step_config(
        kind = "fixed", fixed_step_size = 0.5
      )
    )
  )
  w <- animate_competition_canvas(
    trace, voters = corner_voters, compute_voronoi = TRUE
  )
  d <- trace$dims()

  lo <- w$x$xlim[[1]]
  hi <- w$x$xlim[[2]]
  # The layout only tests the corner case if the box is a square with
  # (1,1) inside it.
  expect_identical(w$x$ylim, w$x$xlim)
  expect_lt(lo, 0)
  expect_gt(hi, 2)

  expected <- list(
    list(c(lo, lo), c(1, lo), c(1, 1), c(lo, 1)),
    list(c(1, lo), c(hi, lo), c(hi, hi), c(1, 1)),
    list(c(lo, 1), c(1, 1), c(hi, hi), c(lo, hi))
  )
  frame_overlays <- w$x$overlays_frames
  expect_length(frame_overlays, d$n_rounds + 1L)
  for (frame in frame_overlays) {
    entries <- frame$candidate_regions
    expect_length(entries, 3L)
    expect_identical(
      sort(vapply(entries, function(e) e$candidate, integer(1))),
      0:2
    )
    total_area <- 0
    for (entry in entries) {
      expect_length(entry$polygons, 1L)
      ring <- entry$polygons[[1]]$ring
      .expect_vertex_set(ring, expected[[entry$candidate + 1L]])
      total_area <- total_area + abs(.ring_area(ring))
    }
    expect_equal(total_area, (hi - lo)^2, tolerance = 1e-12)
  }
})
