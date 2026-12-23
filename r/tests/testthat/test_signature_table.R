# test_signature_table.R: every public signature must match the shared table
# (review package F19).
#
# signatures.tsv lists every public function and method of the R and the
# Python package: its name, its arguments in order, and each default. The same
# file is kept here and in python/tests/, and the Python test
# test_signature_table.py reads its copy and checks that the two copies are
# the same. A row marked "both" is one signature that R and Python share. A
# row marked "r" or "python" exists in one language only, or differs, and
# must carry a note that says why.
#
# So a new difference between the languages fails here and in Python: the
# changed signature no longer matches its "both" row. To change a signature
# on purpose, change it in both languages and edit both copies of the table.
#
# How a signature is written in the table:
#   - name=default for an argument with a default, name without.
#   - NULL stands for R's NULL and Python's None.
#   - An R default that only builds a default configuration, such as
#     make_loss_config(), is written NULL: Python's None means the same there.
#   - Numbers are written the same way in both (1, 0.5, 1e-08), text in
#     double quotes, a vector or tuple as [a, b].
#   - Class() is the constructor, Class.method a method.

.sig_value <- function(expr) {
  if (is.null(expr)) return("NULL")
  if (is.call(expr)) {
    fn <- as.character(expr[[1L]])[1L]
    if (grepl("^make_", fn) && length(expr) == 1L) return("NULL")
    if (fn %in% c("c", "-")) {
      expr <- eval(expr, baseenv())
    } else {
      return(paste(deparse(expr, width.cutoff = 500L), collapse = ""))
    }
  }
  one <- function(v) {
    if (is.logical(v)) return(if (isTRUE(v)) "TRUE" else "FALSE")
    if (is.numeric(v)) return(sprintf("%.15g", v))
    if (is.character(v)) return(paste0("\"", v, "\""))
    paste(deparse(v), collapse = "")
  }
  if (length(expr) == 1L) return(one(expr))
  paste0("[", paste(vapply(expr, one, ""), collapse = ", "), "]")
}

.sig_args <- function(f) {
  fm <- formals(f)
  if (is.null(fm)) return("")
  paste(vapply(names(fm), function(n) {
    # An argument without a default holds the empty symbol.
    if (identical(fm[[n]], quote(expr = ))) n
    else paste0(n, "=", .sig_value(fm[[n]]))
  }, ""), collapse = ", ")
}

.r_signatures <- function() {
  ns <- asNamespace("socialchoicelab")
  rows <- character(0)
  for (n in sort(getNamespaceExports("socialchoicelab"))) {
    obj <- get(n, envir = ns)
    if (inherits(obj, "R6ClassGenerator")) {
      for (m in names(obj$public_methods)) {
        key <- if (m == "initialize") paste0(n, "()") else paste0(n, ".", m)
        rows[key] <- .sig_args(obj$public_methods[[m]])
      }
    } else if (is.function(obj)) {
      rows[n] <- .sig_args(obj)
    }
  }
  rows
}

.read_signature_table <- function() {
  lines <- readLines(test_path("signatures.tsv"), encoding = "UTF-8")
  lines <- lines[nzchar(trimws(lines)) & !startsWith(lines, "#")]
  parts <- strsplit(lines, "\t", fixed = TRUE)
  field <- function(i) {
    vapply(parts, function(p) if (length(p) >= i) p[i] else "", "")
  }
  data.frame(lang = field(1L), name = field(2L), args = field(3L),
             note = field(4L), stringsAsFactors = FALSE)
}

test_that("every R signature matches the table", {
  tab <- .read_signature_table()
  mine <- tab[tab$lang %in% c("both", "r"), ]
  live <- .r_signatures()
  expect_identical(sort(names(live)), sort(mine$name))
  for (n in intersect(names(live), mine$name)) {
    # R and Python must share one signature: change both languages and both
    # copies of the table.
    expect_identical(unname(live[n]), mine$args[mine$name == n], label = n)
  }
})

test_that("a row for one language says why", {
  tab <- .read_signature_table()
  expect_gt(nrow(tab), 0L)
  expect_true(all(tab$lang %in% c("both", "r", "python")))
  one <- tab[tab$lang != "both", ]
  expect_identical(one$name[!nzchar(trimws(one$note))], character(0))
  both <- tab$name[tab$lang == "both"]
  expect_identical(anyDuplicated(both), 0L)
})
