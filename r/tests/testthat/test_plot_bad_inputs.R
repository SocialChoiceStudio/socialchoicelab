# test_plot_bad_inputs.R: the plot functions refuse bad input (review package
# F21).
#
# plot_bad_inputs.tsv is one table of bad inputs for the plot functions. The
# same file is kept in python/tests/, and the Python test
# test_plot_bad_inputs.py checks that the two copies are equal. Each row holds
# the call in R and in Python and the sentence each language must give. The
# two sentences differ only in how a language spells a value (c(2, -2) and
# [2, -2], NaN and nan).

v <- c(0, 0, 1, 0, 0.5, 1)
sq <- c(0.1, 0.1)
fig <- function() plot_spatial_voting(v)
.bad_engine <- function() {
  make_competition_engine_config(
    seat_count = 1L, seat_rule = "plurality_top_k", max_rounds = 2L,
    step_config = make_competition_step_config(
      kind = "fixed", fixed_step_size = 0.5
    )
  )
}
.trace_1d <- function() {
  competition_run(c(0, 2), c("sticker", "sticker"), c(-1, 0.5, 1),
                  dist_config = make_dist_config(),
                  engine_config = .bad_engine())
}
.trace_2d <- function() {
  competition_run(c(0, 0, 2, 1), c("sticker", "sticker"), v,
                  dist_config = make_dist_config(),
                  engine_config = .bad_engine())
}

.payload <- function(f) {
  jsonlite::fromJSON(as.character(htmlwidgets:::toJSON2(f$x)),
                     simplifyVector = FALSE)
}

test_that("every row of plot_bad_inputs.tsv is refused with its sentence", {
  rows <- utils::read.delim(test_path("plot_bad_inputs.tsv"), quote = "",
                            stringsAsFactors = FALSE)
  expect_gt(nrow(rows), 50L)
  tr1 <- .trace_1d()
  tr2 <- .trace_2d()
  env <- environment()
  for (i in seq_len(nrow(rows))) {
    msg <- tryCatch({
      eval(parse(text = rows$r[i]), envir = env)
      "NO ERROR"
    }, error = function(e) conditionMessage(e))
    expect_identical(msg, rows$message_r[i], info = rows$id[i])
  }
})

test_that("a matrix of voters is read by rows in every plot function", {
  m <- matrix(v, ncol = 2, byrow = TRUE)
  expect_identical(.payload(plot_spatial_voting(m)),
                   .payload(plot_spatial_voting(v)))
  expect_identical(.payload(plot_spatial_voting(v, m)),
                   .payload(plot_spatial_voting(v, v)))
  expect_identical(.payload(layer_ic(fig(), m, sq)),
                   .payload(layer_ic(fig(), v, sq)))
  expect_identical(.payload(layer_preferred_regions(fig(), m, sq)),
                   .payload(layer_preferred_regions(fig(), v, sq)))
  expect_identical(.payload(layer_winset(fig(), voters = m, sq = sq)),
                   .payload(layer_winset(fig(), voters = v, sq = sq)))
  expect_identical(.payload(layer_centroid(fig(), m)),
                   .payload(layer_centroid(fig(), v)))
  expect_identical(.payload(layer_marginal_median(fig(), m)),
                   .payload(layer_marginal_median(fig(), v)))
  tr2 <- .trace_2d()
  expect_identical(animate_competition_canvas(tr2, voters = m)$x$voters_x,
                   animate_competition_canvas(tr2, voters = v)$x$voters_x)
  expect_identical(animate_competition_canvas(tr2, voters = m)$x$voters_y,
                   animate_competition_canvas(tr2, voters = v)$x$voters_y)
})

test_that("the first voter of a matrix is its first row", {
  m <- matrix(c(0.1, 0.2,
                0.3, 0.4,
                0.5, 0.6), ncol = 2, byrow = TRUE)
  p <- .payload(plot_spatial_voting(m))
  expect_equal(unlist(p$voters_x), c(0.1, 0.3, 0.5))
  expect_equal(unlist(p$voters_y), c(0.2, 0.4, 0.6))
})

test_that("good input that sits next to a refused one is still drawn", {
  # No voters, but alternatives: allowed.
  p <- .payload(plot_spatial_voting(numeric(0), c(1, 2)))
  expect_length(p$voters_x, 0L)
  expect_equal(unlist(p$alternatives), c(1, 2))
  # No points at all, but both limits: allowed.
  p <- .payload(plot_spatial_voting(numeric(0), xlim = c(-1, 1),
                                    ylim = c(-2, 2)))
  expect_equal(unlist(p$xlim), c(-1, 1))
  expect_equal(unlist(p$ylim), c(-2, 2))
  # No title.
  expect_null(.payload(plot_spatial_voting(v, title = NULL))$title)
  # A radius of 0 and an empty palette.
  expect_equal(layer_yolk(fig(), 0, 0, 0)$x$layers$yolk$r, 0)
  expect_identical(scl_palette("dark2", 0), character(0))
  expect_length(scl_palette("dark2", 2, alpha = 0), 2L)
  # The hull and the boundary as the package returns them.
  expect_true(!is.null(
    layer_convex_hull(fig(), convex_hull_2d(v))$x$layers$convex_hull_xy
  ))
  expect_null(
    layer_convex_hull(fig(), matrix(numeric(0), ncol = 2))$x$layers$convex_hull_xy
  )
  # The animation without voters, and with 1D voters.
  expect_length(animate_competition_canvas(.trace_2d())$x$voters_x, 0L)
  expect_equal(
    unlist(animate_competition_canvas(.trace_1d(), voters = c(-1, 0.5, 1))$x$voters_x),
    c(-1, 0.5, 1)
  )
})
