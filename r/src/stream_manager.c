/* stream_manager.c — .Call() wrappers for SCS_StreamManager.
 *
 * All entry points are registered in init.c.  Every function either returns
 * R_NilValue or a scalar/vector SEXP.  Error propagation is via scs_check()
 * → Rf_error() → R longjmp; no C++ exceptions cross this boundary.
 */

#include "scs_r_helpers.h"
#include <stdint.h>

/* ---------------------------------------------------------------------------
 * GC finalizer — called when the EXTPTR is collected by R's GC, and also
 * called explicitly by r_scs_stream_manager_destroy (R6 finalize).
 * R_ClearExternalPtr ensures the second call is a no-op.
 * --------------------------------------------------------------------------- */
static void stream_manager_finalizer(SEXP ptr) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)R_ExternalPtrAddr(ptr);
    if (mgr) {
        scs_stream_manager_destroy(mgr);
        R_ClearExternalPtr(ptr);
    }
}

/* ---------------------------------------------------------------------------
 * Lifecycle
 * --------------------------------------------------------------------------- */

SEXP r_scs_stream_manager_create(SEXP seed_sexp) {
    char err[SCS_ERR_BUF_SIZE] = {0};
    /* R has no native uint64; a seed is a whole-number double up to 2^53 - 1. */
    uint64_t seed = (uint64_t)scs_r_whole(seed_sexp, "StreamManager",
                                          "master_seed", 0.0, SCS_R_MAX_WHOLE);
    SCS_StreamManager *mgr =
        scs_stream_manager_create(seed, err, SCS_ERR_BUF_SIZE);
    if (!mgr)
        Rf_error("%s", err[0] ? err : "scs_stream_manager_create returned NULL");
    SEXP ptr = PROTECT(R_MakeExternalPtr(mgr, R_NilValue, R_NilValue));
    R_RegisterCFinalizerEx(ptr, stream_manager_finalizer, FALSE);
    UNPROTECT(1);
    return ptr;
}

SEXP r_scs_stream_manager_destroy(SEXP ptr) {
    stream_manager_finalizer(ptr);
    return R_NilValue;
}

SEXP r_scs_register_streams(SEXP ptr, SEXP names_sexp) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    if (TYPEOF(names_sexp) != STRSXP || XLENGTH(names_sexp) < 1 ||
        XLENGTH(names_sexp) > INT_MAX) {
        Rf_error(
            "register: stream_names must be one or more non-empty strings, "
            "but got an object of type '%s' and length %.0f. Pass for "
            "example c(\"voters\", \"ties\").",
            Rf_type2char(TYPEOF(names_sexp)), (double)XLENGTH(names_sexp));
    }
    int n = (int)XLENGTH(names_sexp);
    const char **names = (const char **)R_alloc(n, sizeof(char *));
    for (int i = 0; i < n; i++) {
        SEXP e = STRING_ELT(names_sexp, i);
        if (e == NA_STRING || CHAR(e)[0] == '\0') {
            Rf_error(
                "register: stream_names[%d] is NA or empty, but every stream "
                "name must be a non-empty string. Remove or replace that "
                "element.",
                i + 1);
        }
        names[i] = translateCharUTF8(e);
    }
    char err[SCS_ERR_BUF_SIZE] = {0};
    scs_check(scs_register_streams(mgr, names, n, err, SCS_ERR_BUF_SIZE), err);
    return R_NilValue;
}

SEXP r_scs_reset_all(SEXP ptr, SEXP seed_sexp) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    scs_check(
        scs_reset_all(mgr,
                      (uint64_t)scs_r_whole(seed_sexp, "reset_all",
                                            "master_seed", 0.0,
                                            SCS_R_MAX_WHOLE),
                      err, SCS_ERR_BUF_SIZE),
        err);
    return R_NilValue;
}

SEXP r_scs_reset_stream(SEXP ptr, SEXP name_sexp, SEXP seed_sexp) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    scs_check(scs_reset_stream(mgr, scs_r_stream_name(name_sexp),
                               (uint64_t)scs_r_whole(seed_sexp, "reset_stream",
                                                     "seed", 0.0,
                                                     SCS_R_MAX_WHOLE),
                               err, SCS_ERR_BUF_SIZE),
              err);
    return R_NilValue;
}

SEXP r_scs_skip(SEXP ptr, SEXP name_sexp, SEXP n_sexp) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    scs_check(scs_skip(mgr, scs_r_stream_name(name_sexp),
                       (uint64_t)scs_r_whole(n_sexp, "skip", "n", 0.0,
                                             SCS_R_MAX_WHOLE),
                       err, SCS_ERR_BUF_SIZE),
              err);
    return R_NilValue;
}

/* ---------------------------------------------------------------------------
 * PRNG draws — each returns a scalar SEXP
 * --------------------------------------------------------------------------- */

SEXP r_scs_uniform_real(SEXP ptr, SEXP name, SEXP min_s, SEXP max_s) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    double out;
    scs_check(scs_uniform_real(mgr, scs_r_stream_name(name), asReal(min_s),
                               asReal(max_s), &out, err, SCS_ERR_BUF_SIZE),
              err);
    return ScalarReal(out);
}

SEXP r_scs_normal(SEXP ptr, SEXP name, SEXP mean_s, SEXP sd_s) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    double out;
    scs_check(scs_normal(mgr, scs_r_stream_name(name), asReal(mean_s),
                         asReal(sd_s), &out, err, SCS_ERR_BUF_SIZE),
              err);
    return ScalarReal(out);
}

SEXP r_scs_bernoulli(SEXP ptr, SEXP name, SEXP prob_s) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    int out;
    scs_check(scs_bernoulli(mgr, scs_r_stream_name(name), asReal(prob_s),
                            &out, err, SCS_ERR_BUF_SIZE),
              err);
    return ScalarLogical(out);
}

SEXP r_scs_uniform_int(SEXP ptr, SEXP name, SEXP min_s, SEXP max_s) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    int64_t out;
    scs_check(scs_uniform_int(mgr, scs_r_stream_name(name),
                              (int64_t)scs_r_whole(min_s, "uniform_int", "min",
                                                   -SCS_R_MAX_WHOLE,
                                                   SCS_R_MAX_WHOLE),
                              (int64_t)scs_r_whole(max_s, "uniform_int", "max",
                                                   -SCS_R_MAX_WHOLE,
                                                   SCS_R_MAX_WHOLE),
                              &out, err, SCS_ERR_BUF_SIZE),
              err);
    /* Return as double to avoid int64 truncation (R integers are 32-bit). */
    return ScalarReal((double)out);
}

SEXP r_scs_uniform_choice(SEXP ptr, SEXP name, SEXP n_s) {
    SCS_StreamManager *mgr = (SCS_StreamManager *)get_extptr(ptr);
    if (!mgr)
        Rf_error("StreamManager handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    int64_t out;
    scs_check(scs_uniform_choice(mgr, scs_r_stream_name(name),
                                 (int64_t)scs_r_whole(n_s, "uniform_choice",
                                                      "n", 1.0,
                                                      SCS_R_MAX_WHOLE),
                                 &out, err, SCS_ERR_BUF_SIZE),
              err);
    /* 0-based index, returned as a double: n may exceed R's 32-bit integer,
     * and every value below 2^53 is exact in a double. */
    return ScalarReal((double)out);
}
