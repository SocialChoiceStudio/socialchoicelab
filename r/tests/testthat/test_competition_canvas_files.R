# test_competition_canvas_files.R: saved competition canvas files load in R
# and Python (review package F22).
#
# Two things are held here, each with a twin in the Python test
# test_competition_canvas_files.py:
#
# * canvas_files/ holds .scsview files written by R (r_*.scsview) and by
#   Python (python_*.scsview) for four cases. The same folder is kept in
#   python/tests/, and the Python test checks that the two copies are equal.
#   R loads the files Python wrote and Python loads the files R wrote, and
#   each compares the loaded data with the data it builds itself (numbers to
#   a relative tolerance of 1e-12, everything else exactly). To
#   rebuild the files after a change to the layout, run .cf_write_files()
#   here and write_canvas_files() in the Python test, and copy the folder so
#   that the two copies are equal.
# * canvas_bad_files.tsv is one table of files the loader refuses, with the
#   sentence both languages must give. {path} stands for the path of the
#   file and EMPTY for a file with no text.

.cf_v1 <- c(-1, 0, 1)
.cf_v2 <- c(0, 0, 1, 0, 0.5, 1)

.cf_trace <- function(positions, voters, max_rounds) {
  competition_run(
    positions, c("sticker", "sticker"), voters,
    dist_config = make_dist_config(),
    engine_config = make_competition_engine_config(
      seat_count = 1L, seat_rule = "plurality_top_k",
      max_rounds = max_rounds,
      step_config = make_competition_step_config(
        kind = "fixed", fixed_step_size = 0.5
      )
    )
  )
}

.cf_cases <- list(
  # The seat holder sits on the median voter, so the winset is empty.
  "1d_empty_winset" = function() {
    animate_competition_canvas(.cf_trace(c(0, 2), .cf_v1, 2L),
                               voters = .cf_v1, compute_winset = TRUE)
  },
  "2d_overlays" = function() {
    animate_competition_canvas(
      .cf_trace(c(0, 0, 2, 1), .cf_v2, 2L), voters = .cf_v2,
      width = 800L, height = 600L,
      overlays = list(centroid = centroid_2d(.cf_v2),
                      pareto_set = convex_hull_2d(.cf_v2)),
      compute_ic = TRUE, compute_winset = TRUE
    )
  },
  "2d_plain" = function() {
    animate_competition_canvas(.cf_trace(c(0, 0, 2, 1), .cf_v2, 2L),
                               voters = .cf_v2)
  },
  "2d_zero_rounds" = function() {
    animate_competition_canvas(.cf_trace(c(0, 0, 2, 1), .cf_v2, 0L),
                               voters = .cf_v2)
  }
)

# Rebuild the R-written files. Not run by the tests.
.cf_write_files <- function(dir) {
  for (case in names(.cf_cases)) {
    save_competition_canvas(
      .cf_cases[[case]](),
      file.path(dir, paste0("r_", case, ".scsview"))
    )
  }
}

.cf_file <- function(language, case) {
  test_path("canvas_files", paste0(language, "_", case, ".scsview"))
}

# JSON data in one form: object keys in one order and every number a double
# (the reader gives 2 as an integer and 2.5 as a double).
# A ring, which a built or loaded widget holds as a matrix with one row per
# point, becomes the list of two-number lists that the file reader gives.
.cf_norm <- function(x) {
  if (is.matrix(x)) {
    x <- lapply(seq_len(nrow(x)), function(i) as.list(unname(x[i, ])))
  }
  if (is.list(x)) {
    if (!is.null(names(x))) x <- x[order(names(x), method = "radix")]
    return(lapply(x, .cf_norm))
  }
  if (is.numeric(x)) as.double(x) else x
}

.cf_read <- function(path) jsonlite::read_json(path, simplifyVector = FALSE)

# The stored files were written on macOS. Curve points come from sin() and
# cos(), whose last digit differs between Linux and macOS, so numbers built
# on the test machine are compared with the stored numbers to this relative
# tolerance. Names, text, lengths, NULL and logicals are still compared
# exactly.
.cf_tol <- 1e-12

# The envelope R writes now for a case.
.cf_built <- function(case) {
  tmp <- tempfile(fileext = ".scsview")
  on.exit(unlink(tmp))
  save_competition_canvas(.cf_cases[[case]](), tmp)
  .cf_read(tmp)
}

# ---------------------------------------------------------------------------
# Files written by the other language
# ---------------------------------------------------------------------------

test_that("R loads the file Python wrote, with the data R builds itself", {
  skip_without_lib()
  for (case in names(.cf_cases)) {
    w <- load_competition_canvas(.cf_file("python", case))
    expect_s3_class(w, "htmlwidget")
    expect_no_error(htmltools::as.tags(w))
    expect_equal(.cf_norm(w$x), .cf_norm(.cf_built(case)$payload),
                 tolerance = .cf_tol, info = case)
  }
})

test_that("R still writes the stored file", {
  skip_without_lib()
  for (case in names(.cf_cases)) {
    stored <- .cf_read(.cf_file("r", case))
    built <- .cf_built(case)
    expect_equal(.cf_norm(built$payload), .cf_norm(stored$payload),
                 tolerance = .cf_tol, info = case)
    for (field in c("format", "version", "width", "height")) {
      expect_identical(built[[field]], stored[[field]],
                       info = paste(case, field))
    }
  }
})

test_that("stored files have format scsview and the number 2 as version", {
  files <- list.files(test_path("canvas_files"), pattern = "\\.scsview$",
                      full.names = TRUE)
  expect_length(files, 2L * length(.cf_cases))
  for (f in files) {
    env <- .cf_read(f)
    expect_identical(env$format, "scsview", info = f)
    expect_identical(env$version, 2L, info = f)
  }
})

test_that("a widget saved at the default size stores null, loads and renders", {
  skip_without_lib()
  for (case in c("1d_empty_winset", "2d_plain")) {
    w <- .cf_cases[[case]]()
    expect_null(w$width)
    tmp <- tempfile(fileext = ".scsview")
    save_competition_canvas(w, tmp)
    text <- paste(readLines(tmp, warn = FALSE), collapse = "")
    expect_true(grepl('"width":null,"height":null', text, fixed = TRUE))
    loaded <- load_competition_canvas(tmp)
    expect_null(loaded$width)
    expect_null(loaded$height)
    expect_no_error(htmltools::as.tags(loaded))
    expect_identical(loaded$sizingPolicy, w$sizingPolicy)
    sized <- load_competition_canvas(tmp, width = 700L, height = 300L)
    expect_identical(sized$width, 700L)
    expect_identical(sized$height, 300L)
    unlink(tmp)
  }
})

test_that("a saved file holds the computed numbers exactly", {
  skip_without_lib()
  w <- .cf_cases[["2d_overlays"]]()
  tmp <- tempfile(fileext = ".scsview")
  on.exit(unlink(tmp))
  save_competition_canvas(w, tmp)
  loaded <- load_competition_canvas(tmp)
  expect_identical(.cf_norm(loaded$x$xlim), .cf_norm(w$x$xlim))
  expect_identical(.cf_norm(loaded$x$vote_shares), .cf_norm(w$x$vote_shares))
  expect_identical(.cf_norm(loaded$x$overlays_static$centroid),
                   .cf_norm(w$x$overlays_static$centroid))
  # 1/3 needs 17 significant digits to come back as the same double.
  expect_identical(.cf_norm(loaded$x$voters_y), .cf_norm(w$x$voters_y))
  third <- tempfile(fileext = ".scsview")
  on.exit(unlink(third), add = TRUE)
  w$x$title <- NULL
  w$x$xlim <- list(1 / 3, 2 / 3)
  save_competition_canvas(w, third)
  expect_identical(load_competition_canvas(third)$x$xlim, list(1 / 3, 2 / 3))
})

# ---------------------------------------------------------------------------
# The data itself
# ---------------------------------------------------------------------------

.cf_page <- function(w) as.character(htmlwidgets:::toJSON2(w$x))

test_that("an empty 1D winset is null in the file and in the page", {
  skip_without_lib()
  w <- .cf_cases[["1d_empty_winset"]]()
  expect_length(w$x$winset_intervals_1d, 3L)
  entry <- '{"lo":null,"hi":null,"competitor_idx":0}'
  frames <- paste0('"winset_intervals_1d":[[', entry, "],[", entry, "],[",
                   entry, "]]")
  expect_true(grepl(frames, .cf_page(w), fixed = TRUE))
  tmp <- tempfile(fileext = ".scsview")
  on.exit(unlink(tmp))
  save_competition_canvas(w, tmp)
  text <- paste(readLines(tmp, warn = FALSE), collapse = "")
  expect_true(grepl(frames, text, fixed = TRUE))
  expect_false(grepl("NaN", text, fixed = TRUE))
  # The loaded widget sends the same page data as the widget that was saved.
  expect_identical(.cf_page(load_competition_canvas(tmp)), .cf_page(w))
})

test_that("a 1D winset that is not empty keeps its numbers", {
  skip_without_lib()
  w <- animate_competition_canvas(.cf_trace(c(0.5, 2), .cf_v1, 1L),
                                  voters = .cf_v1, compute_winset = TRUE)
  entry <- w$x$winset_intervals_1d[[1L]][[1L]]
  expect_equal(entry$lo, -0.5)
  expect_equal(entry$hi, 0.5)
})

test_that("frame labels match the frames for 0, 1 and 2 rounds", {
  skip_without_lib()
  labels <- list(
    "0" = list("Final"),
    "1" = list("Round 1", "Final"),
    "2" = list("Round 1", "Round 2", "Final")
  )
  for (n in 0:2) {
    for (dims in 1:2) {
      w <- if (dims == 1L) {
        animate_competition_canvas(.cf_trace(c(0, 2), .cf_v1, n),
                                   voters = .cf_v1)
      } else {
        animate_competition_canvas(.cf_trace(c(0, 0, 2, 1), .cf_v2, n),
                                   voters = .cf_v2)
      }
      info <- paste(n, "rounds,", dims, "D")
      expect_identical(w$x$rounds, labels[[as.character(n)]], info = info)
      expect_length(w$x$positions, n + 1L)
      expect_length(w$x$vote_shares, n + 1L)
      expect_length(w$x$seat_holder_indices, n + 1L)
    }
  }
})

test_that("a payload without overlays has these keys", {
  skip_without_lib()
  w <- .cf_cases[["2d_plain"]]()
  expect_identical(sort(names(w$x)), c(
    "competitor_colors", "competitor_names", "dim_names", "positions",
    "rounds", "seat_holder_indices", "title", "trail", "trail_length",
    "vote_shares", "voter_color", "voters_x", "voters_y", "xlim", "ylim"
  ))
  w1 <- animate_competition_canvas(.cf_trace(c(0, 2), .cf_v1, 2L),
                                   voters = .cf_v1)
  expect_false("overlays_static" %in% names(w1$x))
  expect_false("winset_intervals_1d" %in% names(w1$x))
})

test_that("static overlays are present when given", {
  skip_without_lib()
  w <- .cf_cases[["2d_overlays"]]()
  expect_identical(sort(names(w$x$overlays_static)),
                   c("centroid", "pareto_set"))
  expect_length(w$x$overlays_frames, length(w$x$rounds))
})

test_that("a frame with no overlays is an empty object", {
  winsets <- list(list(), list(list(paths = list(c(0, 0, 1, 0, 1, 1)),
                                  is_hole = list(FALSE),
                                  competitor_idx = 0L)))
  frames <- socialchoicelab:::.build_overlays_frames(2L, winsets = winsets)
  expect_identical(
    as.character(htmlwidgets:::toJSON2(frames)),
    paste0('[{},{"winsets":[{"candidate":0,"polygons":',
           '[{"ring":[[0,0],[1,0],[1,1]],"hole":false}]}]}]')
  )
})

# ---------------------------------------------------------------------------
# Files the loader refuses
# ---------------------------------------------------------------------------

.cf_message <- function(text, ...) {
  path <- tempfile(fileext = ".scsview")
  on.exit(unlink(path))
  if (identical(text, "EMPTY")) {
    file.create(path)
  } else {
    writeLines(text, path)
  }
  msg <- tryCatch({
    load_competition_canvas(path, ...)
    "NO ERROR"
  }, error = function(e) conditionMessage(e))
  gsub(path, "{path}", msg, fixed = TRUE)
}

test_that("every row of canvas_bad_files.tsv is refused with its sentence", {
  rows <- utils::read.delim(test_path("canvas_bad_files.tsv"), quote = "",
                            stringsAsFactors = FALSE, colClasses = "character")
  expect_gt(nrow(rows), 30L)
  for (i in seq_len(nrow(rows))) {
    expect_identical(.cf_message(rows$text[i]), rows$message[i],
                     info = rows$id[i])
  }
})

.cf_good <- paste0(
  '{"format":"scsview","version":2,"width":WIDTH,"height":800,"payload":',
  '{"n_dims":2,"rounds":["Final"],"positions":[[[0,0]]],',
  '"vote_shares":[[1]],"competitor_names":["A"]}}'
)

test_that("a bad stored size is not checked when the size is passed", {
  text <- sub("WIDTH", '"wide"', .cf_good, fixed = TRUE)
  expect_true(grepl('has width "wide"', .cf_message(text), fixed = TRUE))
  expect_identical(.cf_message(text, width = 700L), "NO ERROR")
})

test_that("version two written as a decimal is read", {
  text <- sub("WIDTH", "900", .cf_good, fixed = TRUE)
  text <- sub('"version":2', '"version":2.0', text, fixed = TRUE)
  expect_identical(.cf_message(text), "NO ERROR")
})

test_that("a missing file is still 'file not found'", {
  expect_error(load_competition_canvas(tempfile(fileext = ".scsview")),
               "file not found")
})
