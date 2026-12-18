# test_tie_break_streams.R — Random tie-break with a real StreamManager
# (review findings S03b-001, S04f-002).
#
# Every function that accepts tie_break = "random" is run with a manager whose
# registered names are "registered":
#   - An unregistered name stops with an error naming the stream. Before the
#     fix the error escaped the C library and closed R.
#   - A registered name breaks a real tie, picks one of the tied alternatives,
#     and gives the same result when run again with the same seed.
#
# The Python tests in python/tests/test_tie_break_streams.py check the same
# things; keep the two files in step.

# V0 ranks A>B>C, V1 ranks B>A>C: A and B tie under plurality, Borda,
# antiplurality and the scoring rule (2, 1, 0); C is last under all.
# The utilities are given row by row (voter by voter).
.ab_tie_profile <- function() {
  profile_from_utility_matrix(c(3, 2, 1, 2, 3, 1), 2L, 3L)
}

# Each case: is_ranking, the 1-based alternatives allowed in first place, and
# a function that runs the entry point with the tie-break arguments `...`.
# The pairwise matrix ties every pair, so all three alternatives tie. An
# all-zero matrix reads the same by rows and by columns.
.tb_cases <- list(
  plurality_one_winner = list(
    is_ranking = FALSE, tied = 1:2,
    call = function(...) plurality_one_winner(.ab_tie_profile(), ...)),
  borda_one_winner = list(
    is_ranking = FALSE, tied = 1:2,
    call = function(...) borda_one_winner(.ab_tie_profile(), ...)),
  borda_ranking = list(
    is_ranking = TRUE, tied = 1:2,
    call = function(...) borda_ranking(.ab_tie_profile(), ...)),
  antiplurality_one_winner = list(
    is_ranking = FALSE, tied = 1:2,
    call = function(...) antiplurality_one_winner(.ab_tie_profile(), ...)),
  scoring_rule_one_winner = list(
    is_ranking = FALSE, tied = 1:2,
    call = function(...) {
      scoring_rule_one_winner(.ab_tie_profile(), c(2, 1, 0), ...)
    }),
  rank_by_scores = list(
    is_ranking = TRUE, tied = 1:2,
    call = function(...) rank_by_scores(c(3, 3, 0), ...)),
  pairwise_ranking_from_matrix = list(
    is_ranking = TRUE, tied = 1:3,
    call = function(...) {
      pairwise_ranking_from_matrix(matrix(0L, 3L, 3L), ...)
    })
)

for (.name in names(.tb_cases)) {
  local({
    name <- .name
    case <- .tb_cases[[name]]

    test_that(paste0(name, ": unregistered stream name stops with an error"), {
      skip_without_lib()
      sm <- stream_manager(1, "registered")
      expect_error(
        case$call(tie_break = "random", stream_manager = sm,
                  stream_name = "typo"),
        "\"typo\" is not registered", fixed = TRUE
      )
    })

    test_that(paste0(name, ": registered stream breaks the tie reproducibly"), {
      skip_without_lib()
      run_once <- function() {
        sm <- stream_manager(42, "registered")
        case$call(tie_break = "random", stream_manager = sm,
                  stream_name = "registered")
      }
      first  <- as.integer(run_once())
      second <- as.integer(run_once())
      if (case$is_ranking) {
        expect_identical(sort(first), 1:3)
        expect_true(first[1] %in% case$tied)
        if (name != "pairwise_ranking_from_matrix") {
          expect_identical(first[3], 3L)  # C is last
        }
      } else {
        expect_true(first %in% case$tied)
      }
      expect_identical(first, second)
    })
  })
}
