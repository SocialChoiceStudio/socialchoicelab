# test_stream_name_errors.R — Unregistered stream names outside tie-breaks:
# draws, reset, profile generators and voter sampling.
#
# Each call uses a manager whose registered names are "registered" and passes
# "typo". The error must name the stream and say how to fix it. The Python
# tests in python/tests/test_stream_name_errors.py check the same things; keep
# the two files in step.

.sn_cases <- list(
  uniform_real = function(sm) sm$uniform_real("typo", 0, 1),
  reset_stream = function(sm) sm$reset_stream("typo", 7),
  profile_impartial_culture = function(sm) {
    profile_impartial_culture(3L, 3L, sm, "typo")
  },
  draw_voters = function(sm) {
    draw_voters(3L, make_voter_sampler("uniform", lo = -1, hi = 1), sm, "typo")
  }
)

for (.name in names(.sn_cases)) {
  local({
    name <- .name
    call <- .sn_cases[[name]]
    test_that(paste0(name, ": unregistered stream name says how to fix it"), {
      skip_without_lib()
      sm  <- stream_manager(1, "registered")
      msg <- tryCatch({
        call(sm)
        NA_character_
      }, error = function(e) conditionMessage(e))
      expect_false(is.na(msg))
      expect_true(grepl("\"typo\" is not registered", msg, fixed = TRUE), info = msg)
      expect_true(grepl("Register the name", msg, fixed = TRUE), info = msg)
    })
  })
}
