/* scs_r_helpers.h — internal C helpers shared by all R binding translation units.
 *
 * Include this header (instead of scs_api.h directly) in every .c file in
 * r/src/ that calls C API functions.  It provides:
 *
 *   SCS_ERR_BUF_SIZE   — standard error buffer length
 *   scs_check()        — map C API return codes to Rf_error()
 *   build_dist_config() — extract SCS_DistanceConfig from an R list
 *   build_loss_config() — extract SCS_LossConfig from an R list
 *   get_extptr()        — safely extract a C pointer from an EXTPTR SEXP
 *   scs_cfg_*()         — checked reads of one element of a configuration list
 *   scs_check_real_len() — check a numeric vector's type and length
 *   scs_int_product(), scs_len_div() — counts that must fit in a C int
 *   scs_r_whole()       — one whole number in a stated range, as a double
 *   scs_r_int()         — one whole number that fits a C int
 *   scs_r_stream_name() — one stream name, as UTF-8
 *
 * Every pointer handed to the C API has a length the C API cannot see. The
 * glue must check that length here before the call (review finding S05b-003).
 */

#pragma once

#include <limits.h>
#include <math.h>

#include <R.h>
#include <Rinternals.h>
#include "scs_api.h"

/* Standard error buffer size used by every .Call() wrapper. */
#define SCS_ERR_BUF_SIZE 512

/* scs_check — raise an R error if rc != SCS_OK.
 *
 * Defined static inline so that every translation unit that includes this
 * header compiles its own copy without linker conflicts.
 *
 * This function either returns (when rc == SCS_OK) or longjmps (via
 * Rf_error) and never returns to the caller when rc != SCS_OK. */
static inline void scs_check(int rc, const char *err_buf) {
    if (rc == SCS_OK) return;
    Rf_error("%s",
             (err_buf && err_buf[0]) ? err_buf : "(no error message from C API)");
}

/* ---------------------------------------------------------------------------
 * Checked reads of configuration lists
 *
 * The R constructors (make_dist_config() and friends) validate their
 * arguments and give the end-user message. These checks are the backstop for
 * a list that was edited or built by hand: without them an empty or missing
 * element is read at element 0 and R crashes.
 * --------------------------------------------------------------------------- */

/* scs_cfg_list — require a list of exactly n elements. */
static inline void scs_cfg_list(SEXP cfg, R_xlen_t n, const char *what,
                                const char *ctor) {
    if (TYPEOF(cfg) != VECSXP || XLENGTH(cfg) != n) {
        Rf_error(
            "The %s is not valid: it must be a list of %d elements, but got "
            "an object of type '%s' and length %.0f. Build it with %s() and "
            "do not add, remove or reorder its elements.",
            what, (int)n, Rf_type2char(TYPEOF(cfg)), (double)XLENGTH(cfg),
            ctor);
    }
}

/* scs_cfg_real — read element i as one double that is not NA or NaN. */
static inline double scs_cfg_real(SEXP cfg, int i, const char *what,
                                  const char *field, const char *ctor) {
    SEXP e = VECTOR_ELT(cfg, i);
    if (TYPEOF(e) != REALSXP || XLENGTH(e) != 1 || ISNAN(REAL(e)[0])) {
        Rf_error(
            "The %s is not valid: '%s' must be a single number (not NA), but "
            "got an object of type '%s' and length %.0f. Build the "
            "configuration with %s() and supply one number for '%s'.",
            what, field, Rf_type2char(TYPEOF(e)), (double)XLENGTH(e), ctor,
            field);
    }
    return REAL(e)[0];
}

/* scs_cfg_int — read element i as one integer or logical that is not NA. */
static inline int scs_cfg_int(SEXP cfg, int i, const char *what,
                              const char *field, const char *ctor) {
    SEXP e = VECTOR_ELT(cfg, i);
    int ok = (TYPEOF(e) == INTSXP || TYPEOF(e) == LGLSXP) && XLENGTH(e) == 1;
    int value = NA_INTEGER;
    if (ok) value = (TYPEOF(e) == INTSXP) ? INTEGER(e)[0] : LOGICAL(e)[0];
    if (!ok || value == NA_INTEGER) {
        Rf_error(
            "The %s is not valid: '%s' must be a single whole number or "
            "TRUE/FALSE (not NA), but got an object of type '%s' and length "
            "%.0f. Build the configuration with %s() and supply one value "
            "for '%s'.",
            what, field, Rf_type2char(TYPEOF(e)), (double)XLENGTH(e), ctor,
            field);
    }
    return value;
}

/* scs_check_real_len — require a numeric (double) vector of exactly `need`
 * values. `why` says where the required length comes from. */
static inline void scs_check_real_len(SEXP x, R_xlen_t need, const char *fn,
                                      const char *arg, const char *why) {
    if (TYPEOF(x) != REALSXP || XLENGTH(x) != need) {
        Rf_error(
            "%s: %s must be a numeric vector of length %.0f (%s), but got an "
            "object of type '%s' and length %.0f. Supply exactly %.0f "
            "numbers for %s.",
            fn, arg, (double)need, why, Rf_type2char(TYPEOF(x)),
            (double)XLENGTH(x), (double)need, arg);
    }
}

/* scs_int_product — a * b as a C int, or an R error when the product does not
 * fit. The C API takes counts and buffer sizes as int. */
static inline int scs_int_product(R_xlen_t a, R_xlen_t b, const char *fn,
                                  const char *what) {
    double p = (double)a * (double)b;
    if (a < 0 || b < 0 || p > (double)INT_MAX) {
        Rf_error(
            "%s: %s is %.0f x %.0f, which is outside the range the library "
            "can handle (0 to %d). Use a smaller problem.",
            fn, what, (double)a, (double)b, INT_MAX);
    }
    return (int)(a * b);
}

/* scs_len_div — XLENGTH(x) / per as a C int, or an R error when the length
 * is not a whole number of items or the count does not fit. The R functions
 * check the shape first and give the end-user message (.points_2d() in
 * R/utils.R); this is the backstop for a direct .Call(), so that a trailing
 * value is never dropped without a message (review finding S05d-003). */
static inline int scs_len_div(SEXP x, int per) {
    if (per < 1 || XLENGTH(x) % per != 0) {
        Rf_error(
            "A vector of length %.0f was supplied where %d values per item "
            "are needed, so it does not hold a whole number of items. Supply "
            "%d values per item.",
            (double)XLENGTH(x), per, per);
    }
    R_xlen_t n = XLENGTH(x) / per;
    if (n > (R_xlen_t)INT_MAX) {
        Rf_error(
            "A vector of length %.0f was supplied, which holds more items "
            "than the library can handle (%d). Use a smaller problem.",
            (double)XLENGTH(x), INT_MAX);
    }
    return (int)n;
}

/* build_dist_config — build SCS_DistanceConfig from the R list produced by
 * make_dist_config() in R/utils.R.
 *
 * List element order is fixed by contract between make_dist_config() and this
 * function; the list must NOT be reordered in R:
 *   [[1]] distance_type  integer(1)
 *   [[2]] weights        numeric vector  (pointer borrowed — keep list PROTECT'd)
 *   [[3]] n_weights      integer(1)      (redundant; derived from weights length)
 *   [[4]] order_p        numeric(1)
 *
 * On return n_weights >= 1, so callers may divide by it.
 */
static inline SCS_DistanceConfig build_dist_config(SEXP dcfg) {
    static const char *what = "distance configuration";
    static const char *ctor = "make_dist_config";
    SCS_DistanceConfig cfg;
    scs_cfg_list(dcfg, 4, what, ctor);
    cfg.distance_type =
        (SCS_DistanceType)scs_cfg_int(dcfg, 0, what, "distance_type", ctor);
    SEXP w = VECTOR_ELT(dcfg, 1);
    if (TYPEOF(w) != REALSXP || XLENGTH(w) < 1 ||
        XLENGTH(w) > (R_xlen_t)INT_MAX) {
        Rf_error(
            "The %s is not valid: 'weights' must be a numeric vector with at "
            "least one value (one per dimension), but got an object of type "
            "'%s' and length %.0f. Build the configuration with %s() and "
            "supply one weight per dimension.",
            what, Rf_type2char(TYPEOF(w)), (double)XLENGTH(w), ctor);
    }
    cfg.salience_weights = REAL(w);
    cfg.n_weights        = (int)XLENGTH(w);
    cfg.order_p          = scs_cfg_real(dcfg, 3, what, "order_p", ctor);
    return cfg;
}

/* build_loss_config — build SCS_LossConfig from the R list produced by
 * make_loss_config() in R/utils.R.
 *
 * List element order is fixed by contract:
 *   [[1]] loss_type    integer(1)
 *   [[2]] sensitivity  numeric(1)
 *   [[3]] max_loss     numeric(1)
 *   [[4]] steepness    numeric(1)
 */
static inline SCS_LossConfig build_loss_config(SEXP lcfg) {
    static const char *what = "loss configuration";
    static const char *ctor = "make_loss_config";
    SCS_LossConfig cfg;
    scs_cfg_list(lcfg, 4, what, ctor);
    cfg.loss_type =
        (SCS_LossType)scs_cfg_int(lcfg, 0, what, "loss_type", ctor);
    cfg.sensitivity = scs_cfg_real(lcfg, 1, what, "sensitivity", ctor);
    cfg.max_loss    = scs_cfg_real(lcfg, 2, what, "max_loss", ctor);
    cfg.steepness   = scs_cfg_real(lcfg, 3, what, "steepness", ctor);
    return cfg;
}

/* get_extptr — extract the C pointer from an EXTPTR SEXP.
 * Returns NULL if ptr has been cleared (R_ClearExternalPtr) or is R_NilValue. */
static inline void *get_extptr(SEXP ptr) {
    if (ptr == R_NilValue) return NULL;
    return R_ExternalPtrAddr(ptr);
}

/* ---------------------------------------------------------------------------
 * Seeds, whole numbers and stream names (review findings S05b-006, S05b-010)
 *
 * The R functions check these arguments first and give the end-user message.
 * The checks here are the backstop for a direct .Call(): converting a double
 * that is negative, NaN or out of range to a 64-bit integer is undefined in
 * C, so the conversion must never see such a value.
 * --------------------------------------------------------------------------- */

/* Largest whole number a double holds exactly together with its neighbours:
 * 2^53 - 1. Seeds and whole-number arguments are limited to it. */
#define SCS_R_MAX_WHOLE 9007199254740991.0

/* scs_r_whole — read one whole number in [lo, hi] from an integer or double
 * vector of length 1. The result converts exactly to int64_t or uint64_t. */
static inline double scs_r_whole(SEXP x, const char *fn, const char *arg,
                                 double lo, double hi) {
    double v = NA_REAL;
    int ok = (TYPEOF(x) == REALSXP || TYPEOF(x) == INTSXP) && XLENGTH(x) == 1;
    if (ok) {
        if (TYPEOF(x) == REALSXP) {
            v = REAL(x)[0];
        } else if (INTEGER(x)[0] != NA_INTEGER) {
            v = (double)INTEGER(x)[0];
        }
    }
    if (!ok || !R_FINITE(v) || v != floor(v) || v < lo || v > hi) {
        Rf_error(
            "%s: %s must be a single whole number from %.0f to %.0f, but got "
            "an object of type '%s' and length %.0f%s. Pass one whole number "
            "in that range.",
            fn, arg, lo, hi, Rf_type2char(TYPEOF(x)), (double)XLENGTH(x),
            ok ? " whose value is outside it" : "");
    }
    return v;
}

/* scs_r_int — read one whole number that fits a C int. Used for every count,
 * sample size and threshold a user can pass. asInteger() is not used for
 * these: it drops a fraction, turns "3" into 3 and TRUE into 1, and turns NA
 * into INT_MIN (review finding S05a-013). */
static inline int scs_r_int(SEXP x, const char *arg) {
    return (int)scs_r_whole(x, "socialchoicelab", arg, -(double)INT_MAX,
                            (double)INT_MAX);
}

/* scs_r_stream_name — read one stream name. The library derives the stream
 * from the bytes of the name, so the name is always passed as UTF-8: the
 * same name then selects the same stream whatever encoding R stored it in,
 * and the same stream as in Python. */
static inline const char *scs_r_stream_name(SEXP x) {
    if (TYPEOF(x) != STRSXP || XLENGTH(x) != 1 ||
        STRING_ELT(x, 0) == NA_STRING || CHAR(STRING_ELT(x, 0))[0] == '\0') {
        Rf_error(
            "stream_name must be a single non-empty string (not NA), but got "
            "an object of type '%s' and length %.0f. Pass one stream name, "
            "for example \"voters\".",
            Rf_type2char(TYPEOF(x)), (double)XLENGTH(x));
    }
    return translateCharUTF8(STRING_ELT(x, 0));
}
