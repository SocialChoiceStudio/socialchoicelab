/* competition.c — .Call() wrappers for SCS_CompetitionTrace and
 * SCS_CompetitionExperiment.
 *
 * The C API uses 0-based round indices; the R layer translates user-facing
 * 1-based round indices before calling these wrappers.
 */

#include <stdio.h>
#include <string.h>

#include "scs_r_helpers.h"

static void competition_trace_finalizer(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)R_ExternalPtrAddr(ptr);
    if (trace) {
        scs_competition_trace_destroy(trace);
        R_ClearExternalPtr(ptr);
    }
}

static void competition_experiment_finalizer(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)R_ExternalPtrAddr(ptr);
    if (experiment) {
        scs_competition_experiment_destroy(experiment);
        R_ClearExternalPtr(ptr);
    }
}

static SEXP wrap_competition_trace(SCS_CompetitionTrace *trace, const char *err) {
    if (!trace) {
        Rf_error("%s", err[0] ? err : "competition trace factory returned NULL");
    }
    SEXP ptr = PROTECT(R_MakeExternalPtr(trace, R_NilValue, R_NilValue));
    R_RegisterCFinalizerEx(ptr, competition_trace_finalizer, FALSE);
    UNPROTECT(1);
    return ptr;
}

static SEXP wrap_competition_experiment(SCS_CompetitionExperiment *experiment,
                                        const char *err) {
    if (!experiment) {
        Rf_error("%s",
                 err[0] ? err : "competition experiment factory returned NULL");
    }
    SEXP ptr = PROTECT(R_MakeExternalPtr(experiment, R_NilValue, R_NilValue));
    R_RegisterCFinalizerEx(ptr, competition_experiment_finalizer, FALSE);
    UNPROTECT(1);
    return ptr;
}

/* The three builders below read lists made by the make_competition_*_config()
 * constructors in R/utils.R. Element order is fixed by contract. Every read is
 * checked (scs_cfg_*), so an empty, missing or mistyped element gives an R
 * error and never a read of element 0 of an empty vector. */

static SCS_CompetitionStepConfig build_competition_step_config(SEXP cfg_s) {
    static const char *what = "competition step configuration";
    static const char *ctor = "make_competition_step_config";
    SCS_CompetitionStepConfig cfg;
    scs_cfg_list(cfg_s, 6, what, ctor);
    cfg.kind = (SCS_CompetitionStepPolicyKind)scs_cfg_int(cfg_s, 0, what,
                                                          "kind", ctor);
    cfg.fixed_step_size =
        scs_cfg_real(cfg_s, 1, what, "fixed_step_size", ctor);
    cfg.min_step_size = scs_cfg_real(cfg_s, 2, what, "min_step_size", ctor);
    cfg.max_step_size = scs_cfg_real(cfg_s, 3, what, "max_step_size", ctor);
    cfg.proportionality_constant =
        scs_cfg_real(cfg_s, 4, what, "proportionality_constant", ctor);
    cfg.jitter = scs_cfg_real(cfg_s, 5, what, "jitter", ctor);
    return cfg;
}

static SCS_CompetitionTerminationConfig build_competition_termination_config(
    SEXP cfg_s) {
    static const char *what = "competition termination configuration";
    static const char *ctor = "make_competition_termination_config";
    SCS_CompetitionTerminationConfig cfg;
    scs_cfg_list(cfg_s, 8, what, ctor);
    cfg.stop_on_convergence =
        scs_cfg_int(cfg_s, 0, what, "stop_on_convergence", ctor);
    cfg.position_epsilon =
        scs_cfg_real(cfg_s, 1, what, "position_epsilon", ctor);
    cfg.stop_on_cycle = scs_cfg_int(cfg_s, 2, what, "stop_on_cycle", ctor);
    cfg.cycle_memory = scs_cfg_int(cfg_s, 3, what, "cycle_memory", ctor);
    cfg.signature_resolution =
        scs_cfg_real(cfg_s, 4, what, "signature_resolution", ctor);
    cfg.stop_on_no_improvement =
        scs_cfg_int(cfg_s, 5, what, "stop_on_no_improvement", ctor);
    cfg.no_improvement_window =
        scs_cfg_int(cfg_s, 6, what, "no_improvement_window", ctor);
    cfg.objective_epsilon =
        scs_cfg_real(cfg_s, 7, what, "objective_epsilon", ctor);
    return cfg;
}

static SCS_CompetitionEngineConfig build_competition_engine_config(SEXP cfg_s) {
    static const char *what = "competition engine configuration";
    static const char *ctor = "make_competition_engine_config";
    SCS_CompetitionEngineConfig cfg;
    scs_cfg_list(cfg_s, 7, what, ctor);
    cfg.seat_count = scs_cfg_int(cfg_s, 0, what, "seat_count", ctor);
    cfg.seat_rule =
        (SCS_CompetitionSeatRule)scs_cfg_int(cfg_s, 1, what, "seat_rule", ctor);
    cfg.step_config = build_competition_step_config(VECTOR_ELT(cfg_s, 2));
    cfg.boundary_policy = (SCS_CompetitionBoundaryPolicy)scs_cfg_int(
        cfg_s, 3, what, "boundary_policy", ctor);
    cfg.objective_kind = (SCS_CompetitionObjectiveKind)scs_cfg_int(
        cfg_s, 4, what, "objective_kind", ctor);
    cfg.max_rounds = scs_cfg_int(cfg_s, 5, what, "max_rounds", ctor);
    cfg.termination =
        build_competition_termination_config(VECTOR_ELT(cfg_s, 6));
    return cfg;
}

/* competition_round — the 0-based round index the R layer passes after its own
 * check. Read as one whole number that fits a C int, never with asInteger(),
 * which turns NA into INT_MIN and drops a fraction (review finding S05b-008). */
static int competition_round(SEXP round_0based) {
    return (int)scs_r_whole(round_0based, "CompetitionTrace", "round", 0.0,
                            (double)INT_MAX);
}

static SEXP build_position_matrix(const double *values, int n_competitors,
                                  int n_dims) {
    SEXP result = PROTECT(allocMatrix(REALSXP, n_competitors, n_dims));
    double *dst = REAL(result);
    for (int c = 0; c < n_competitors; ++c) {
        for (int d = 0; d < n_dims; ++d) {
            dst[c + d * n_competitors] = values[c * n_dims + d];
        }
    }
    SEXP rownames = PROTECT(allocVector(STRSXP, n_competitors));
    SEXP colnames = PROTECT(allocVector(STRSXP, n_dims));
    SEXP dimnames = PROTECT(allocVector(VECSXP, 2));
    char buf[32];
    for (int c = 0; c < n_competitors; ++c) {
        snprintf(buf, sizeof(buf), "competitor%d", c + 1);
        SET_STRING_ELT(rownames, c, mkChar(buf));
    }
    for (int d = 0; d < n_dims; ++d) {
        snprintf(buf, sizeof(buf), "dim%d", d + 1);
        SET_STRING_ELT(colnames, d, mkChar(buf));
    }
    SET_VECTOR_ELT(dimnames, 0, rownames);
    SET_VECTOR_ELT(dimnames, 1, colnames);
    setAttrib(result, R_DimNamesSymbol, dimnames);
    UNPROTECT(4);
    return result;
}

static SEXP build_named_share_vector(const double *values, int n_competitors) {
    SEXP result = PROTECT(allocVector(REALSXP, n_competitors));
    memcpy(REAL(result), values, (size_t)n_competitors * sizeof(double));
    SEXP names = PROTECT(allocVector(STRSXP, n_competitors));
    char buf[32];
    for (int i = 0; i < n_competitors; ++i) {
        snprintf(buf, sizeof(buf), "competitor%d", i + 1);
        SET_STRING_ELT(names, i, mkChar(buf));
    }
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

/* check_competition_inputs — the C API takes n_competitors, n_voters and
 * n_dims and reads that many values from each pointer. Check every vector
 * against those counts before the call and return n_voters.
 *
 * n_dims is the number of weights in the distance configuration
 * (build_dist_config guarantees it is >= 1, so the division is safe);
 * n_competitors is the number of strategy kinds. */
static int check_competition_inputs(const char *fn, SEXP competitor_positions,
                                    SEXP competitor_headings,
                                    SEXP strategy_kinds, SEXP voter_ideals,
                                    int n_dims) {
    if (TYPEOF(strategy_kinds) != INTSXP || XLENGTH(strategy_kinds) < 1 ||
        XLENGTH(strategy_kinds) > (R_xlen_t)INT_MAX) {
        Rf_error(
            "%s: strategy_kinds must name at least one competitor, but got "
            "an object of type '%s' and length %.0f. Supply one strategy "
            "kind per competitor.",
            fn, Rf_type2char(TYPEOF(strategy_kinds)),
            (double)XLENGTH(strategy_kinds));
    }
    const R_xlen_t n_competitors = XLENGTH(strategy_kinds);
    const int n_values = scs_int_product(
        n_competitors, n_dims, fn, "the number of competitors times n_dims");
    scs_check_real_len(competitor_positions, n_values, fn,
                       "competitor_positions",
                       "one coordinate per competitor per dimension");
    if (!Rf_isNull(competitor_headings)) {
        scs_check_real_len(competitor_headings, n_values, fn,
                           "competitor_headings",
                           "one coordinate per competitor per dimension, "
                           "or NULL");
    }
    if (TYPEOF(voter_ideals) != REALSXP || XLENGTH(voter_ideals) < n_dims ||
        XLENGTH(voter_ideals) % n_dims != 0) {
        Rf_error(
            "%s: voter_ideals must be a numeric vector with %d value(s) per "
            "voter and at least one voter, but got an object of type '%s' "
            "and length %.0f. Supply %d coordinate(s) for every voter, or "
            "change the number of dimensions in dist_config.",
            fn, n_dims, Rf_type2char(TYPEOF(voter_ideals)),
            (double)XLENGTH(voter_ideals), n_dims);
    }
    return scs_len_div(voter_ideals, n_dims);
}

SEXP r_scs_competition_run(SEXP competitor_positions, SEXP competitor_headings,
                           SEXP strategy_kinds, SEXP voter_ideals,
                           SEXP dist_cfg, SEXP engine_cfg, SEXP mgr_ptr) {
    SCS_DistanceConfig dc = build_dist_config(dist_cfg);
    SCS_CompetitionEngineConfig cfg = build_competition_engine_config(engine_cfg);
    SCS_StreamManager *mgr = Rf_isNull(mgr_ptr)
                                 ? NULL
                                 : (SCS_StreamManager *)get_extptr(mgr_ptr);
    if (!Rf_isNull(mgr_ptr) && !mgr) {
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    }
    const int n_dims = dc.n_weights;
    const int n_voters = check_competition_inputs(
        "competition_run", competitor_positions, competitor_headings,
        strategy_kinds, voter_ideals, n_dims);
    const int n_competitors = (int)XLENGTH(strategy_kinds);
    const double *heading_ptr =
        Rf_isNull(competitor_headings) ? NULL : REAL(competitor_headings);
    char err[SCS_ERR_BUF_SIZE] = {0};
    SCS_CompetitionTrace *trace = scs_competition_run(
        REAL(competitor_positions), heading_ptr, INTEGER(strategy_kinds),
        n_competitors, REAL(voter_ideals), n_voters, n_dims, &dc, &cfg, mgr,
        err, SCS_ERR_BUF_SIZE);
    return wrap_competition_trace(trace, err);
}

SEXP r_scs_competition_trace_destroy(SEXP ptr) {
    competition_trace_finalizer(ptr);
    return R_NilValue;
}

SEXP r_scs_competition_trace_dims(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(VECSXP, 3));
    SEXP names = PROTECT(allocVector(STRSXP, 3));
    SET_VECTOR_ELT(result, 0, ScalarInteger(n_rounds));
    SET_STRING_ELT(names, 0, mkChar("n_rounds"));
    SET_VECTOR_ELT(result, 1, ScalarInteger(n_competitors));
    SET_STRING_ELT(names, 1, mkChar("n_competitors"));
    SET_VECTOR_ELT(result, 2, ScalarInteger(n_dims));
    SET_STRING_ELT(names, 2, mkChar("n_dims"));
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

SEXP r_scs_competition_trace_termination(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int terminated_early = 0;
    SCS_CompetitionTerminationReason reason;
    scs_check(scs_competition_trace_termination(trace, &terminated_early, &reason,
                                                err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(VECSXP, 2));
    SEXP names = PROTECT(allocVector(STRSXP, 2));
    SET_VECTOR_ELT(result, 0, ScalarLogical(terminated_early));
    SET_STRING_ELT(names, 0, mkChar("terminated_early"));
    SET_VECTOR_ELT(result, 1, ScalarInteger((int)reason));
    SET_STRING_ELT(names, 1, mkChar("reason"));
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

SEXP r_scs_competition_trace_round_positions(SEXP ptr, SEXP round_0based) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, scs_int_product(n_competitors, n_dims, "CompetitionTrace",
                                  "n_competitors * n_dims")));
    scs_check(scs_competition_trace_round_positions(
                  trace, competition_round(round_0based), REAL(buffer),
                  scs_int_product(n_competitors, n_dims, "CompetitionTrace",
                                  "n_competitors * n_dims"), err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_position_matrix(REAL(buffer), n_competitors, n_dims);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_trace_final_positions(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, scs_int_product(n_competitors, n_dims, "CompetitionTrace",
                                  "n_competitors * n_dims")));
    scs_check(scs_competition_trace_final_positions(
                  trace, REAL(buffer), scs_int_product(n_competitors, n_dims, "CompetitionTrace",
                                  "n_competitors * n_dims"), err,
                  SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_position_matrix(REAL(buffer), n_competitors, n_dims);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_trace_round_vote_shares(SEXP ptr, SEXP round_0based) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, n_competitors));
    scs_check(scs_competition_trace_round_vote_shares(
                  trace, competition_round(round_0based), REAL(buffer), n_competitors,
                  err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_named_share_vector(REAL(buffer), n_competitors);
  UNPROTECT(1);
  return result;
}

SEXP r_scs_competition_trace_round_seat_shares(SEXP ptr, SEXP round_0based) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, n_competitors));
    scs_check(scs_competition_trace_round_seat_shares(
                  trace, competition_round(round_0based), REAL(buffer), n_competitors,
                  err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_named_share_vector(REAL(buffer), n_competitors);
  UNPROTECT(1);
  return result;
}

SEXP r_scs_competition_trace_round_vote_totals(SEXP ptr, SEXP round_0based) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(INTSXP, n_competitors));
    scs_check(scs_competition_trace_round_vote_totals(
                  trace, competition_round(round_0based), INTEGER(result), n_competitors,
                  err, SCS_ERR_BUF_SIZE),
              err);
    SEXP names = PROTECT(allocVector(STRSXP, n_competitors));
    char buf[32];
    for (int i = 0; i < n_competitors; ++i) {
        snprintf(buf, sizeof(buf), "competitor%d", i + 1);
        SET_STRING_ELT(names, i, mkChar(buf));
    }
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

SEXP r_scs_competition_trace_round_seat_totals(SEXP ptr, SEXP round_0based) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(INTSXP, n_competitors));
    scs_check(scs_competition_trace_round_seat_totals(
                  trace, competition_round(round_0based), INTEGER(result), n_competitors,
                  err, SCS_ERR_BUF_SIZE),
              err);
    SEXP names = PROTECT(allocVector(STRSXP, n_competitors));
    char buf[32];
    for (int i = 0; i < n_competitors; ++i) {
        snprintf(buf, sizeof(buf), "competitor%d", i + 1);
        SET_STRING_ELT(names, i, mkChar(buf));
    }
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

SEXP r_scs_competition_trace_final_vote_shares(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, n_competitors));
    scs_check(scs_competition_trace_final_vote_shares(
                  trace, REAL(buffer), n_competitors, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_named_share_vector(REAL(buffer), n_competitors);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_trace_final_seat_shares(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, n_competitors));
    scs_check(scs_competition_trace_final_seat_shares(
                  trace, REAL(buffer), n_competitors, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_named_share_vector(REAL(buffer), n_competitors);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_trace_strategy_kinds(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_rounds = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_trace_dims(trace, &n_rounds, &n_competitors,
                                         &n_dims, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(INTSXP, n_competitors));
    scs_check(scs_competition_trace_strategy_kinds(
                  trace, INTEGER(result), n_competitors, err, SCS_ERR_BUF_SIZE),
              err);

    /* Map integer enum values to human-readable strings. */
    static const char *STRATEGY_LABELS[] = {"sticker", "hunter", "aggregator",
                                            "predator", "hunter_sticker"};
    SEXP str_result = PROTECT(allocVector(STRSXP, n_competitors));
    int *raw = INTEGER(result);
    for (int i = 0; i < n_competitors; ++i) {
        int kind = raw[i];
        const char *label =
            (kind >= 0 && kind <= 4) ? STRATEGY_LABELS[kind] : "unknown";
        SET_STRING_ELT(str_result, i, mkChar(label));
    }
    UNPROTECT(2);
    return str_result;
}

/* r_scs_competition_trace_dist_config — report the DistanceConfig this trace
 * actually ran under. Returns a list shaped like make_dist_config()'s return
 * value (R/utils.R): [[1]] distance_type (int), [[2]] weights (numeric),
 * [[3]] n_weights (int), [[4]] order_p (numeric). Used by
 * animate_competition_canvas() to default overlay distance configs to the
 * trace's own metric and to guard Euclidean-only overlays (Voronoi). See
 * docs/status/ROADMAP.md Non-Euclidean geometry. */
SEXP r_scs_competition_trace_dist_config(SEXP ptr) {
    SCS_CompetitionTrace *trace = (SCS_CompetitionTrace *)get_extptr(ptr);
    if (!trace) {
        Rf_error("CompetitionTrace handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    SCS_DistanceType distance_type;
    double order_p = 0.0;
    int n_weights = 0;
    /* Size query: NULL out_weights, 0 capacity. */
    scs_check(scs_competition_trace_dist_config(
                  trace, &distance_type, &order_p, &n_weights, NULL, 0,
                  err, SCS_ERR_BUF_SIZE),
              err);

    SEXP weights = PROTECT(allocVector(REALSXP, n_weights));
    scs_check(scs_competition_trace_dist_config(
                  trace, &distance_type, &order_p, &n_weights, REAL(weights),
                  n_weights, err, SCS_ERR_BUF_SIZE),
              err);

    SEXP result = PROTECT(allocVector(VECSXP, 4));
    SEXP names = PROTECT(allocVector(STRSXP, 4));
    SET_VECTOR_ELT(result, 0, ScalarInteger((int)distance_type));
    SET_VECTOR_ELT(result, 1, weights);
    SET_VECTOR_ELT(result, 2, ScalarInteger(n_weights));
    SET_VECTOR_ELT(result, 3, ScalarReal(order_p));
    SET_STRING_ELT(names, 0, mkChar("distance_type"));
    SET_STRING_ELT(names, 1, mkChar("weights"));
    SET_STRING_ELT(names, 2, mkChar("n_weights"));
    SET_STRING_ELT(names, 3, mkChar("order_p"));
    Rf_setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(3);
    return result;
}

SEXP r_scs_competition_run_experiment(SEXP competitor_positions,
                                      SEXP competitor_headings,
                                      SEXP strategy_kinds, SEXP voter_ideals,
                                      SEXP dist_cfg, SEXP engine_cfg,
                                      SEXP master_seed_s, SEXP num_runs_s) {
    SCS_DistanceConfig dc = build_dist_config(dist_cfg);
    SCS_CompetitionEngineConfig cfg = build_competition_engine_config(engine_cfg);
    const int n_dims = dc.n_weights;
    const int n_voters = check_competition_inputs(
        "competition_run_experiment", competitor_positions,
        competitor_headings, strategy_kinds, voter_ideals, n_dims);
    const int n_competitors = (int)XLENGTH(strategy_kinds);
    const double *heading_ptr =
        Rf_isNull(competitor_headings) ? NULL : REAL(competitor_headings);
    char err[SCS_ERR_BUF_SIZE] = {0};
    SCS_CompetitionExperiment *experiment = scs_competition_run_experiment(
        REAL(competitor_positions), heading_ptr, INTEGER(strategy_kinds),
        n_competitors, REAL(voter_ideals), n_voters, n_dims, &dc, &cfg,
        (uint64_t)scs_r_whole(master_seed_s, "competition_run_experiment",
                              "master_seed", 0.0, SCS_R_MAX_WHOLE),
        (int)scs_r_whole(num_runs_s, "competition_run_experiment", "num_runs",
                         1.0, (double)INT_MAX),
        err, SCS_ERR_BUF_SIZE);
    return wrap_competition_experiment(experiment, err);
}

SEXP r_scs_competition_experiment_destroy(SEXP ptr) {
    competition_experiment_finalizer(ptr);
    return R_NilValue;
}

SEXP r_scs_competition_experiment_dims(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(VECSXP, 3));
    SEXP names = PROTECT(allocVector(STRSXP, 3));
    SET_VECTOR_ELT(result, 0, ScalarInteger(num_runs));
    SET_STRING_ELT(names, 0, mkChar("n_runs"));
    SET_VECTOR_ELT(result, 1, ScalarInteger(n_competitors));
    SET_STRING_ELT(names, 1, mkChar("n_competitors"));
    SET_VECTOR_ELT(result, 2, ScalarInteger(n_dims));
    SET_STRING_ELT(names, 2, mkChar("n_dims"));
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

SEXP r_scs_competition_experiment_summary(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    double mean_rounds = 0.0;
    double early_rate = 0.0;
    scs_check(scs_competition_experiment_summary(experiment, &mean_rounds,
                                                 &early_rate, err,
                                                 SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(VECSXP, 2));
    SEXP names = PROTECT(allocVector(STRSXP, 2));
    SET_VECTOR_ELT(result, 0, ScalarReal(mean_rounds));
    SET_STRING_ELT(names, 0, mkChar("mean_rounds"));
    SET_VECTOR_ELT(result, 1, ScalarReal(early_rate));
    SET_STRING_ELT(names, 1, mkChar("early_termination_rate"));
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

SEXP r_scs_competition_experiment_mean_final_vote_shares(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, n_competitors));
    scs_check(scs_competition_experiment_mean_final_vote_shares(
                  experiment, REAL(buffer), n_competitors, err,
                  SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_named_share_vector(REAL(buffer), n_competitors);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_mean_final_seat_shares(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP buffer = PROTECT(allocVector(REALSXP, n_competitors));
    scs_check(scs_competition_experiment_mean_final_seat_shares(
                  experiment, REAL(buffer), n_competitors, err,
                  SCS_ERR_BUF_SIZE),
              err);
    SEXP result = build_named_share_vector(REAL(buffer), n_competitors);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_run_round_counts(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(INTSXP, num_runs));
    scs_check(scs_competition_experiment_run_round_counts(
                  experiment, INTEGER(result), num_runs, err, SCS_ERR_BUF_SIZE),
              err);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_run_termination_reasons(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(INTSXP, num_runs));
    scs_check(scs_competition_experiment_run_termination_reasons(
                  experiment,
                  (SCS_CompetitionTerminationReason *)INTEGER(result), num_runs,
                  err, SCS_ERR_BUF_SIZE),
              err);
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_run_terminated_early_flags(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    int *flags = (int *)R_alloc((size_t)num_runs, sizeof(int));
    scs_check(scs_competition_experiment_run_terminated_early_flags(
                  experiment, flags, num_runs, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(LGLSXP, num_runs));
    for (int i = 0; i < num_runs; ++i) LOGICAL(result)[i] = flags[i];
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_run_final_vote_shares(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocMatrix(REALSXP, num_runs, n_competitors));
    double *tmp = (double *)R_alloc((size_t)num_runs * n_competitors, sizeof(double));
    scs_check(scs_competition_experiment_run_final_vote_shares(
                  experiment, tmp, scs_int_product(num_runs, n_competitors, "CompetitionExperiment",
                                  "num_runs * n_competitors"), err,
                  SCS_ERR_BUF_SIZE),
              err);
    double *dst = REAL(result);
    for (int run = 0; run < num_runs; ++run) {
        for (int c = 0; c < n_competitors; ++c) {
            dst[run + c * num_runs] = tmp[run * n_competitors + c];
        }
    }
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_run_final_seat_shares(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocMatrix(REALSXP, num_runs, n_competitors));
    double *tmp = (double *)R_alloc((size_t)num_runs * n_competitors, sizeof(double));
    scs_check(scs_competition_experiment_run_final_seat_shares(
                  experiment, tmp, scs_int_product(num_runs, n_competitors, "CompetitionExperiment",
                                  "num_runs * n_competitors"), err,
                  SCS_ERR_BUF_SIZE),
              err);
    double *dst = REAL(result);
    for (int run = 0; run < num_runs; ++run) {
        for (int c = 0; c < n_competitors; ++c) {
            dst[run + c * num_runs] = tmp[run * n_competitors + c];
        }
    }
    UNPROTECT(1);
    return result;
}

SEXP r_scs_competition_experiment_run_final_positions(SEXP ptr) {
    SCS_CompetitionExperiment *experiment =
        (SCS_CompetitionExperiment *)get_extptr(ptr);
    if (!experiment) {
        Rf_error(
            "CompetitionExperiment handle is NULL or has already been destroyed.");
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    int num_runs = 0;
    int n_competitors = 0;
    int n_dims = 0;
    scs_check(scs_competition_experiment_dims(experiment, &num_runs,
                                              &n_competitors, &n_dims, err,
                                              SCS_ERR_BUF_SIZE),
              err);
    const int n_values = scs_int_product(
        scs_int_product(num_runs, n_competitors, "CompetitionExperiment",
                        "num_runs * n_competitors"),
        n_dims, "CompetitionExperiment", "num_runs * n_competitors * n_dims");
    /* The C API fills the buffer in C order: run, then competitor, then
     * dimension (the last index varies fastest). An R array varies its first
     * index fastest, so each value is moved to its R position. Without this
     * the array has the right dimensions but the wrong contents (review
     * finding S06b-001). */
    double *tmp = (double *)R_alloc((size_t)n_values, sizeof(double));
    scs_check(scs_competition_experiment_run_final_positions(
                  experiment, tmp, n_values, err, SCS_ERR_BUF_SIZE),
              err);
    SEXP result = PROTECT(allocVector(REALSXP, n_values));
    double *dst = REAL(result);
    for (int run = 0; run < num_runs; ++run) {
        for (int c = 0; c < n_competitors; ++c) {
            for (int d = 0; d < n_dims; ++d) {
                dst[run + (size_t)num_runs * (c + (size_t)n_competitors * d)] =
                    tmp[((size_t)run * n_competitors + c) * n_dims + d];
            }
        }
    }
    SEXP dim = PROTECT(allocVector(INTSXP, 3));
    INTEGER(dim)[0] = num_runs;
    INTEGER(dim)[1] = n_competitors;
    INTEGER(dim)[2] = n_dims;
    setAttrib(result, R_DimSymbol, dim);
    UNPROTECT(2);
    return result;
}
