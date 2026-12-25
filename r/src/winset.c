/* winset.c — .Call() wrappers for SCS_Winset.
 *
 * Factory functions return a new EXTPTR that owns a heap-allocated SCS_Winset.
 * The GC finalizer (winset_finalizer) is the primary owner; the R6 finalize()
 * method calls r_scs_winset_destroy which is a safe no-op if already freed.
 */

#include "scs_r_helpers.h"

/* ---------------------------------------------------------------------------
 * GC finalizer and EXTPTR wrapper helper
 * --------------------------------------------------------------------------- */

static void winset_finalizer(SEXP ptr) {
    SCS_Winset *ws = (SCS_Winset *)R_ExternalPtrAddr(ptr);
    if (ws) {
        scs_winset_destroy(ws);
        R_ClearExternalPtr(ptr);
    }
}

/* Wrap a freshly created SCS_Winset* into a protected EXTPTR and return it.
 * Calls Rf_error if ws == NULL (factory returned NULL on error). */
static SEXP wrap_winset(SCS_Winset *ws, const char *err) {
    if (!ws)
        Rf_error("%s", err[0] ? err : "winset factory returned NULL");
    SEXP ptr = PROTECT(R_MakeExternalPtr(ws, R_NilValue, R_NilValue));
    R_RegisterCFinalizerEx(ptr, winset_finalizer, FALSE);
    UNPROTECT(1);
    return ptr;
}

/* ---------------------------------------------------------------------------
 * Factory functions
 * --------------------------------------------------------------------------- */

SEXP r_scs_winset_2d(SEXP sqx, SEXP sqy, SEXP voter_xy, SEXP k_s,
                     SEXP samples_s, SEXP dist_cfg) {
    SCS_DistanceConfig dc = build_dist_config(dist_cfg);
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_voters = scs_len_div(voter_xy, 2);
    SCS_Winset *ws =
        scs_winset_2d(asReal(sqx), asReal(sqy), REAL(voter_xy), n_voters, &dc,
                      scs_r_int(k_s, "k"), scs_r_int(samples_s, "num_samples"), err,
                      SCS_ERR_BUF_SIZE);
    return wrap_winset(ws, err);
}

SEXP r_scs_weighted_winset_2d(SEXP sqx, SEXP sqy, SEXP voter_xy, SEXP weights,
                               SEXP threshold_s, SEXP samples_s,
                               SEXP dist_cfg) {
    SCS_DistanceConfig dc = build_dist_config(dist_cfg);
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_voters = scs_len_div(voter_xy, 2);
    /* The C API reads n_voters doubles from weights. */
    scs_check_real_len(weights, n_voters, "weighted_winset_2d", "weights",
                       "one weight per voter");
    SCS_Winset *ws = scs_weighted_winset_2d(
        asReal(sqx), asReal(sqy), REAL(voter_xy), n_voters, REAL(weights), &dc,
        asReal(threshold_s), scs_r_int(samples_s, "num_samples"), err, SCS_ERR_BUF_SIZE);
    return wrap_winset(ws, err);
}

SEXP r_scs_winset_with_veto_2d(SEXP sqx, SEXP sqy, SEXP voter_xy,
                                SEXP veto_xy, SEXP k_s, SEXP samples_s,
                                SEXP dist_cfg) {
    SCS_DistanceConfig dc = build_dist_config(dist_cfg);
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_voters = scs_len_div(voter_xy, 2);
    int n_veto = scs_len_div(veto_xy, 2);
    const double *veto_ptr = (n_veto > 0) ? REAL(veto_xy) : NULL;
    SCS_Winset *ws = scs_winset_with_veto_2d(
        asReal(sqx), asReal(sqy), REAL(voter_xy), n_voters, &dc, veto_ptr,
        n_veto, scs_r_int(k_s, "k"), scs_r_int(samples_s, "num_samples"), err, SCS_ERR_BUF_SIZE);
    return wrap_winset(ws, err);
}

/* ---------------------------------------------------------------------------
 * Lifecycle
 * --------------------------------------------------------------------------- */

SEXP r_scs_winset_destroy(SEXP ptr) {
    winset_finalizer(ptr);
    return R_NilValue;
}

SEXP r_scs_winset_clone(SEXP ptr) {
    SCS_Winset *ws = (SCS_Winset *)get_extptr(ptr);
    if (!ws) Rf_error("Winset handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    SCS_Winset *clone = scs_winset_clone(ws, err, SCS_ERR_BUF_SIZE);
    return wrap_winset(clone, err);
}

/* ---------------------------------------------------------------------------
 * Query functions
 * --------------------------------------------------------------------------- */

SEXP r_scs_winset_is_empty(SEXP ptr) {
    SCS_Winset *ws = (SCS_Winset *)get_extptr(ptr);
    if (!ws) Rf_error("Winset handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    int out;
    scs_check(scs_winset_is_empty(ws, &out, err, SCS_ERR_BUF_SIZE), err);
    return ScalarLogical(out);
}

SEXP r_scs_winset_contains_point_2d(SEXP ptr, SEXP x, SEXP y) {
    SCS_Winset *ws = (SCS_Winset *)get_extptr(ptr);
    if (!ws) Rf_error("Winset handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    int out;
    scs_check(scs_winset_contains_point_2d(ws, asReal(x), asReal(y), &out, err,
                                           SCS_ERR_BUF_SIZE),
              err);
    return ScalarLogical(out);
}

SEXP r_scs_winset_bbox_2d(SEXP ptr) {
    SCS_Winset *ws = (SCS_Winset *)get_extptr(ptr);
    if (!ws) Rf_error("Winset handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};
    int found;
    double min_x, min_y, max_x, max_y;
    scs_check(scs_winset_bbox_2d(ws, &found, &min_x, &min_y, &max_x, &max_y,
                                 err, SCS_ERR_BUF_SIZE),
              err);
    if (!found) return R_NilValue;
    SEXP result = PROTECT(allocVector(VECSXP, 4));
    SEXP names = PROTECT(allocVector(STRSXP, 4));
    SET_VECTOR_ELT(result, 0, ScalarReal(min_x));
    SET_STRING_ELT(names, 0, mkChar("min_x"));
    SET_VECTOR_ELT(result, 1, ScalarReal(min_y));
    SET_STRING_ELT(names, 1, mkChar("min_y"));
    SET_VECTOR_ELT(result, 2, ScalarReal(max_x));
    SET_STRING_ELT(names, 2, mkChar("max_x"));
    SET_VECTOR_ELT(result, 3, ScalarReal(max_y));
    SET_STRING_ELT(names, 3, mkChar("max_y"));
    setAttrib(result, R_NamesSymbol, names);
    UNPROTECT(2);
    return result;
}

/* r_scs_winset_boundary_2d — two-call pattern hidden from the user.
 *
 * Returns a named list:
 *   $xy           numeric matrix (n_vertices × 2), columns named "x" and "y"
 *   $path_starts  integer vector of 1-based row offsets where each path starts
 *   $path_is_hole logical vector; TRUE if the path is a hole
 */
SEXP r_scs_winset_boundary_2d(SEXP ptr) {
    SCS_Winset *ws = (SCS_Winset *)get_extptr(ptr);
    if (!ws) Rf_error("Winset handle is NULL or has already been destroyed.");
    char err[SCS_ERR_BUF_SIZE] = {0};

    /* 1. Query sizes. */
    int n_xy_pairs, n_paths;
    scs_check(scs_winset_boundary_size_2d(ws, &n_xy_pairs, &n_paths, err,
                                          SCS_ERR_BUF_SIZE),
              err);

    /* 2. Allocate temporary C buffers (R_alloc — freed after .Call returns). */
    double *tmp_xy = (double *)R_alloc((size_t)n_xy_pairs * 2, sizeof(double));
    int *tmp_starts = (int *)R_alloc((size_t)n_paths, sizeof(int));
    int *tmp_holes = (int *)R_alloc((size_t)n_paths, sizeof(int));

    int out_xy_n, out_n_paths;
    scs_check(scs_winset_sample_boundary_2d(ws, tmp_xy, n_xy_pairs, &out_xy_n,
                                            tmp_starts, n_paths, tmp_holes,
                                            &out_n_paths, err, SCS_ERR_BUF_SIZE),
              err);

    /* 3. De-interleave [x0,y0,x1,y1,...] into an out_xy_n × 2 column-major
     *    matrix (column 1 = x coords, column 2 = y coords). */
    SEXP xy_mat = PROTECT(allocMatrix(REALSXP, out_xy_n, 2));
    double *dst = REAL(xy_mat);
    for (int i = 0; i < out_xy_n; i++) {
        dst[i]             = tmp_xy[2 * i];      /* column 1: x */
        dst[out_xy_n + i]  = tmp_xy[2 * i + 1]; /* column 2: y */
    }
    SEXP colnames = PROTECT(allocVector(STRSXP, 2));
    SET_STRING_ELT(colnames, 0, mkChar("x"));
    SET_STRING_ELT(colnames, 1, mkChar("y"));
    SEXP dimnames = PROTECT(allocVector(VECSXP, 2));
    SET_VECTOR_ELT(dimnames, 0, R_NilValue);
    SET_VECTOR_ELT(dimnames, 1, colnames);
    setAttrib(xy_mat, R_DimNamesSymbol, dimnames);
    UNPROTECT(2); /* colnames, dimnames (now referenced by xy_mat) */

    /* 4. Convert path_starts from 0-based to 1-based. */
    SEXP starts_sexp = PROTECT(allocVector(INTSXP, out_n_paths));
    for (int i = 0; i < out_n_paths; i++)
        INTEGER(starts_sexp)[i] = tmp_starts[i] + 1;

    SEXP is_hole_sexp = PROTECT(allocVector(LGLSXP, out_n_paths));
    for (int i = 0; i < out_n_paths; i++)
        LOGICAL(is_hole_sexp)[i] = tmp_holes[i];

    /* 5. Build and return the named list. */
    SEXP result = PROTECT(allocVector(VECSXP, 3));
    SEXP rnames = PROTECT(allocVector(STRSXP, 3));
    SET_VECTOR_ELT(result, 0, xy_mat);
    SET_STRING_ELT(rnames, 0, mkChar("xy"));
    SET_VECTOR_ELT(result, 1, starts_sexp);
    SET_STRING_ELT(rnames, 1, mkChar("path_starts"));
    SET_VECTOR_ELT(result, 2, is_hole_sexp);
    SET_STRING_ELT(rnames, 2, mkChar("path_is_hole"));
    setAttrib(result, R_NamesSymbol, rnames);
    UNPROTECT(5); /* xy_mat, starts_sexp, is_hole_sexp, result, rnames */
    return result;
}

/* r_scs_winset_2d_export_boundary: winset and boundary export in one .Call,
 * without handing an SCS_Winset* to R. Returns named list: empty (logical),
 * paths (VECSXP of flat REAL per ring), is_hole (INTSXP, 0/1 per path).
 *
 * The winset is built once. Its size and its points are read from that one
 * object, which is then released. Calling scs_winset_2d_export_boundary
 * twice (once for the size, once for the points) built the whole winset
 * twice (review finding S07b-003). The object is held in a protected EXTPTR
 * with the usual finalizer, so an R error below cannot leak it. */
SEXP r_scs_winset_2d_export_boundary(SEXP sqx, SEXP sqy, SEXP voter_xy,
                                     SEXP k_s, SEXP samples_s, SEXP dist_cfg) {
    SCS_DistanceConfig dc = build_dist_config(dist_cfg);
    char err[SCS_ERR_BUF_SIZE] = {0};
    int n_voters = scs_len_div(voter_xy, 2);
    int k = scs_r_int(k_s, "k");
    int samples = scs_r_int(samples_s, "num_samples");
    SCS_Winset *ws = scs_winset_2d(asReal(sqx), asReal(sqy), REAL(voter_xy),
                                   n_voters, &dc, k, samples, err,
                                   SCS_ERR_BUF_SIZE);
    SEXP holder = PROTECT(wrap_winset(ws, err));
    int is_empty = 0;
    scs_check(scs_winset_is_empty(ws, &is_empty, err, SCS_ERR_BUF_SIZE), err);

    if (is_empty) {
        winset_finalizer(holder);
        SEXP result = PROTECT(allocVector(VECSXP, 3));
        SEXP rnames = PROTECT(allocVector(STRSXP, 3));
        SET_VECTOR_ELT(result, 0, ScalarLogical(1));
        SET_STRING_ELT(rnames, 0, mkChar("empty"));
        SET_VECTOR_ELT(result, 1, R_NilValue);
        SET_STRING_ELT(rnames, 1, mkChar("paths"));
        SET_VECTOR_ELT(result, 2, R_NilValue);
        SET_STRING_ELT(rnames, 2, mkChar("is_hole"));
        setAttrib(result, R_NamesSymbol, rnames);
        UNPROTECT(3); /* holder, result, rnames */
        return result;
    }

    int nx = 0, np = 0;
    scs_check(scs_winset_boundary_size_2d(ws, &nx, &np, err, SCS_ERR_BUF_SIZE),
              err);
    double *tmp_xy = (double *)R_alloc((size_t)nx * 2, sizeof(double));
    int *tmp_starts = (int *)R_alloc((size_t)np, sizeof(int));
    int *tmp_holes = (int *)R_alloc((size_t)np, sizeof(int));
    int nx2 = 0, np2 = 0;
    scs_check(scs_winset_sample_boundary_2d(ws, tmp_xy, nx, &nx2, tmp_starts,
                                            np, tmp_holes, &np2, err,
                                            SCS_ERR_BUF_SIZE),
              err);
    winset_finalizer(holder); /* release the winset now, not at the next GC */

    SEXP paths = PROTECT(allocVector(VECSXP, np2));
    for (int p = 0; p < np2; ++p) {
        int s = tmp_starts[p];
        int e = (p + 1 < np2) ? tmp_starts[p + 1] : nx2;
        int nv = e - s;
        SEXP flat = PROTECT(allocVector(REALSXP, nv * 2));
        double *dst = REAL(flat);
        for (int j = 0; j < nv; ++j) {
            dst[2 * j] = tmp_xy[2 * (s + j)];
            dst[2 * j + 1] = tmp_xy[2 * (s + j) + 1];
        }
        SET_VECTOR_ELT(paths, p, flat);
        UNPROTECT(1);
    }
    SEXP is_hole_vec = PROTECT(allocVector(INTSXP, np2));
    for (int p = 0; p < np2; ++p)
        INTEGER(is_hole_vec)[p] = tmp_holes[p];

    SEXP result = PROTECT(allocVector(VECSXP, 3));
    SEXP rnames = PROTECT(allocVector(STRSXP, 3));
    SET_VECTOR_ELT(result, 0, ScalarLogical(0));
    SET_STRING_ELT(rnames, 0, mkChar("empty"));
    SET_VECTOR_ELT(result, 1, paths);
    SET_STRING_ELT(rnames, 1, mkChar("paths"));
    SET_VECTOR_ELT(result, 2, is_hole_vec);
    SET_STRING_ELT(rnames, 2, mkChar("is_hole"));
    setAttrib(result, R_NamesSymbol, rnames);
    UNPROTECT(5); /* holder, paths, is_hole_vec, result, rnames */
    return result;
}

/* ---------------------------------------------------------------------------
 * Boolean set operations — each returns a new owned EXTPTR
 * --------------------------------------------------------------------------- */

typedef SCS_Winset *(*winset_bool_fn)(const SCS_Winset *, const SCS_Winset *,
                                      char *, int);

static SEXP winset_bool_op(SEXP a, SEXP b, winset_bool_fn op,
                           const char *opname) {
    SCS_Winset *wa = (SCS_Winset *)get_extptr(a);
    SCS_Winset *wb = (SCS_Winset *)get_extptr(b);
    if (!wa) Rf_error("%s: first Winset handle is NULL.", opname);
    if (!wb) Rf_error("%s: second Winset handle is NULL.", opname);
    char err[SCS_ERR_BUF_SIZE] = {0};
    SCS_Winset *result = op(wa, wb, err, SCS_ERR_BUF_SIZE);
    return wrap_winset(result, err);
}

SEXP r_scs_winset_union(SEXP a, SEXP b) {
    return winset_bool_op(a, b, scs_winset_union, "winset_union");
}
SEXP r_scs_winset_intersection(SEXP a, SEXP b) {
    return winset_bool_op(a, b, scs_winset_intersection, "winset_intersection");
}
SEXP r_scs_winset_difference(SEXP a, SEXP b) {
    return winset_bool_op(a, b, scs_winset_difference, "winset_difference");
}
SEXP r_scs_winset_symmetric_difference(SEXP a, SEXP b) {
    return winset_bool_op(a, b, scs_winset_symmetric_difference,
                          "winset_symmetric_difference");
}
