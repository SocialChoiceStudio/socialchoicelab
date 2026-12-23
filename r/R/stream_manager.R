#' StreamManager: reproducible pseudo-random number streams
#'
#' Wraps the \code{SCS_StreamManager} C handle. All PRNG calls go through
#' named streams derived from a single master seed, enabling full
#' reproducibility. Registering the stream names first protects against a
#' mistyped name; see \code{register}.
#'
#' A seed is a single whole number from 0 to 2^53 - 1 (9007199254740991),
#' the same range as in the Python package. A stream name is a single
#' non-empty string; it is passed to the library as UTF-8. Anything else
#' stops with an error that states the value that was passed.
#'
#' @examples
#' \dontrun{
#'   sm <- StreamManager$new(master_seed = 42, stream_names = "sim")
#'   sm$uniform_real("sim", 0, 1)
#'   sm$reset_all(42)
#' }
#' @importFrom R6 R6Class
#' @export
StreamManager <- R6::R6Class(
  "StreamManager",
  private = list(
    ptr = NULL,
    # Called automatically by R's GC; also invoked by the C-level finalizer.
    finalize = function() {
      .Call("r_scs_stream_manager_destroy", private$ptr,
            PACKAGE = "socialchoicelab")
    }
  ),
  public = list(

    #' @description Create a new StreamManager.
    #' @param master_seed Master seed: a single whole number from 0 to
    #'   2^53 - 1.
    #' @param stream_names Optional character vector. Stream names to register
    #'   immediately after creation. \code{NULL} (the default) registers none.
    initialize = function(master_seed, stream_names = NULL) {
      master_seed <- .check_seed(master_seed, "StreamManager", "master_seed")
      if (!is.null(stream_names)) {
        stream_names <- .check_stream_names(stream_names)
      }
      private$ptr <- .Call("r_scs_stream_manager_create",
                           master_seed,
                           PACKAGE = "socialchoicelab")
      if (!is.null(stream_names)) {
        .Call("r_scs_register_streams", private$ptr,
              stream_names,
              PACKAGE = "socialchoicelab")
      }
      invisible(self)
    },

    #' @description Register allowed stream names. Once any names are
    #'   registered, every function that takes a stream name (the draw
    #'   methods, profile generators, voter sampling and
    #'   \code{tie_break = "random"}) accepts only registered names, and any
    #'   other name stops with an error that names it. If no names are
    #'   registered, any name is accepted. Each call replaces the names
    #'   registered before.
    #' @param stream_names Character vector of one or more non-empty stream
    #'   names. An empty vector is an error, so the registered names cannot
    #'   be removed by accident.
    #' @return \code{self} invisibly.
    register = function(stream_names) {
      .Call("r_scs_register_streams", private$ptr,
            .check_stream_names(stream_names),
      PACKAGE = "socialchoicelab")
      invisible(self)
    },

    #' @description Reset all streams with a new master seed.
    #' @param master_seed New master seed: a single whole number from 0 to
    #'   2^53 - 1.
    #' @return \code{self} invisibly.
    reset_all = function(master_seed) {
      .Call("r_scs_reset_all", private$ptr,
            .check_seed(master_seed, "reset_all", "master_seed"),
      PACKAGE = "socialchoicelab")
      invisible(self)
    },

    #' @description Reset a single named stream to a new seed.
    #' @param stream_name Character. The stream to reset.
    #' @param seed New seed for this stream: a single whole number from 0 to
    #'   2^53 - 1.
    #' @return \code{self} invisibly.
    reset_stream = function(stream_name, seed) {
      .Call("r_scs_reset_stream", private$ptr, .check_stream_name(stream_name),
            .check_seed(seed, "reset_stream", "seed"),
      PACKAGE = "socialchoicelab")
      invisible(self)
    },

    #' @description Skip (discard) \code{n} values in a named stream.
    #' @param stream_name Character.
    #' @param n Number of values to skip: a single whole number from 0 to
    #'   2^53 - 1.
    #' @return \code{self} invisibly.
    skip = function(stream_name, n) {
      .Call("r_scs_skip", private$ptr, .check_stream_name(stream_name),
            .check_whole(n, "skip", "n", 0, .SCS_MAX_WHOLE),
      PACKAGE = "socialchoicelab")
      invisible(self)
    },

    #' @description Draw a uniform real in \code{[min, max)}.
    #' @param stream_name Character.
    #' @param min,max Range boundaries.
    #' @return Scalar double.
    uniform_real = function(stream_name, min = 0.0, max = 1.0) {
      .Call("r_scs_uniform_real", private$ptr, .check_stream_name(stream_name),
            as.double(min), as.double(max),
      PACKAGE = "socialchoicelab")
    },

    #' @description Draw a normal variate N(mean, stddev^2).
    #' @param stream_name Character.
    #' @param mean,stddev Distribution parameters.
    #' @return Scalar double.
    normal = function(stream_name, mean = 0.0, stddev = 1.0) {
      .Call("r_scs_normal", private$ptr, .check_stream_name(stream_name),
            as.double(mean), as.double(stddev),
      PACKAGE = "socialchoicelab")
    },

    #' @description Draw a Bernoulli variate.
    #' @param stream_name Character.
    #' @param probability Probability of \code{TRUE}.
    #' @return Logical scalar.
    bernoulli = function(stream_name, probability) {
      .Call("r_scs_bernoulli", private$ptr, .check_stream_name(stream_name),
            as.double(probability),
      PACKAGE = "socialchoicelab")
    },

    #' @description Draw a uniform integer in \code{[min, max]}.
    #' @param stream_name Character.
    #' @param min,max Range (inclusive): single whole numbers from
    #'   -(2^53 - 1) to 2^53 - 1, with \code{min <= max}.
    #' @return Scalar double (to accommodate values beyond R's 32-bit integer).
    uniform_int = function(stream_name, min, max) {
      .Call("r_scs_uniform_int", private$ptr, .check_stream_name(stream_name),
            .check_whole(min, "uniform_int", "min", -.SCS_MAX_WHOLE,
                         .SCS_MAX_WHOLE),
            .check_whole(max, "uniform_int", "max", -.SCS_MAX_WHOLE,
                         .SCS_MAX_WHOLE),
      PACKAGE = "socialchoicelab")
    },

    #' @description Draw a uniform choice index in \code{[0, n)} (0-based).
    #' @param stream_name Character.
    #' @param n Number of choices: a single whole number from 1 to 2^53 - 1.
    #' @return Scalar double holding a whole number (0-based index). It is a
    #'   double, as for \code{uniform_int}, because \code{n} may exceed R's
    #'   32-bit integer.
    uniform_choice = function(stream_name, n) {
      .Call("r_scs_uniform_choice", private$ptr,
            .check_stream_name(stream_name),
            .check_whole(n, "uniform_choice", "n", 1, .SCS_MAX_WHOLE),
      PACKAGE = "socialchoicelab")
    }
  )
)
