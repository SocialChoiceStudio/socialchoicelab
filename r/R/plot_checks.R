# plot_checks.R: input checks shared by the plot functions (review package
# F21).
#
# Before F21 the plot functions did not check what they were given. A voter
# with a missing value was drawn at x = 0, an odd number of values lost its
# last number, and a matrix was read column by column, all with no message.
# Each helper here stops with an end-user sentence: what failed, what was
# entered, and how to fix it. The sentences are the same as in
# python/src/socialchoicelab/_plot_checks.py, apart from how each language
# spells a value (c(0, 0) and [0, 0]). The shared table of bad inputs is
# r/tests/testthat/plot_bad_inputs.tsv (a copy of python/tests/
# plot_bad_inputs.tsv).

# A non-finite number as it is named in a message.
.plot_nonfinite_name <- function(v) {
  if (is.nan(v)) "NaN" else if (is.na(v)) "NA" else if (v > 0) "Inf" else "-Inf"
}

.plot_check_finite <- function(x, arg, fn) {
  bad <- which(!is.finite(x))
  if (length(bad) > 0L) {
    stop(fn, ": ", arg, " holds ", .plot_nonfinite_name(x[bad[1L]]),
         " as value number ", bad[1L], ", but every coordinate must be a ",
         "finite number. Remove the point or fill in the missing value.",
         call. = FALSE)
  }
  invisible(NULL)
}

# A list of 2D points for a plot: the shapes .points_2d() accepts (a flat
# vector x1, y1, x2, y2, ... or a matrix with one row per point and 2
# columns, read by rows), and every value finite. Returns a flat double
# vector. An empty list is allowed and stays empty.
.plot_points_2d <- function(x, arg, fn) {
  flat <- .points_2d(x, arg, fn)
  .plot_check_finite(flat, arg, fn)
  flat
}

# One 2D point for a plot: exactly 2 finite numbers.
.plot_point_2d <- function(x, arg, fn) {
  pt <- .point_2d(x, arg, fn)
  .plot_check_finite(pt, arg, fn)
  pt
}

# The voters of a 1D run: a flat list of finite numbers, or a matrix with one
# row per voter and 1 column (the shape Python's competition_run takes).
.plot_numbers <- function(x, arg, fn) {
  d <- dim(x)
  bad_shape <- !is.null(d) && (length(d) != 2L || d[2L] != 1L)
  if (!is.numeric(x) || bad_shape) {
    stop(fn, ": ", arg, " must be a flat list of numbers or a matrix with 1 ",
         "column, but got ",
         if (bad_shape) {
           paste0("an array of shape ", paste(d, collapse = " x "))
         } else {
           .describe_value(x)
         },
         ". Supply one number for each voter.", call. = FALSE)
  }
  x <- as.double(x)
  .plot_check_finite(x, arg, fn)
  x
}

# One finite number, optionally of at least `at_least`.
.plot_number <- function(x, arg, fn, at_least = NULL) {
  ok <- is.numeric(x) && length(x) == 1L && is.finite(x) &&
    (is.null(at_least) || x >= at_least)
  if (!ok) {
    stop(fn, ": ", arg, " must be a single finite number",
         if (!is.null(at_least)) paste0(" of at least ", at_least) else "",
         ", but got ", .describe_value(x), ". Supply one number, for ",
         "example ", arg, " = 1.", call. = FALSE)
  }
  as.double(x)
}

# Names for `n` points. `what` is the plural noun ("voters").
.plot_names <- function(x, n, arg, fn, what) {
  x <- as.character(x)
  if (length(x) != n) {
    stop(fn, ": ", arg, " has ", length(x), " names, but the number of ",
         what, " is ", n, ". Supply one name for each, or leave ", arg,
         " out for the default names.", call. = FALSE)
  }
  x
}

# The two axis labels.
.plot_dim_names <- function(x, fn) {
  if (!is.character(x) || length(x) != 2L || anyNA(x)) {
    stop(fn, ": dim_names must be exactly 2 names, one for each dimension, ",
         "but got ", .describe_value(x), ". Supply for example dim_names = ",
         "c(\"Dimension 1\", \"Dimension 2\").", call. = FALSE)
  }
  x
}

# Axis limits: 2 finite numbers, the smaller first.
.plot_limits <- function(x, arg, fn) {
  ok <- is.numeric(x) && is.null(dim(x)) && length(x) == 2L &&
    all(is.finite(x)) && x[1L] < x[2L]
  if (!ok) {
    stop(fn, ": ", arg, " must be 2 finite numbers with the smaller one ",
         "first, but got ", .show_value(x), ". Supply for example ", arg,
         " = c(-1, 1), or leave ", arg, " out to fit the data.",
         call. = FALSE)
  }
  as.double(x)
}

# A width or height in pixels: a whole number of at least 1.
.plot_size <- function(x, arg, fn) {
  as.integer(.check_whole(x, fn, arg, 1, .Machine$integer.max))
}

# An opacity from 0 (clear) to 1 (solid).
.plot_alpha <- function(x, fn) {
  ok <- is.numeric(x) && length(x) == 1L && is.finite(x) && x >= 0 && x <= 1
  if (!ok) {
    stop(fn, ": alpha is ", .show_value(x), ", but it must be a single ",
         "number from 0 to 1. Supply for example alpha = 0.5.",
         call. = FALSE)
  }
  as.double(x)
}

# A competition trace, where the animation needs one.
.plot_trace <- function(x) {
  .check_object(x, "CompetitionTrace", "trace",
                "Pass the trace that competition_run() returns.")
}
