#ifndef MAT_ARITH_H
#define MAT_ARITH_H

#include "mat_types.h"

/*
 * out = a + b and out = a - b
 *
 * out may be a or b (e.g. a = a + b), but not a view of the same data with
 * different strides
 */
mat_status_t mat_add(const mat_t *a, const mat_t *b, mat_t *out);
mat_status_t mat_sub(const mat_t *a, const mat_t *b, mat_t *out);
mat_status_t mat_scale(const mat_t *a, mat_real_t s, mat_t *out);
mat_status_t mat_add_scale(const mat_t *a, const mat_t *b, mat_real_t s, mat_t *out);
mat_status_t mat_sum_rows(const mat_t *a, mat_t *out);
mat_status_t mat_hadamard_prod(const mat_t *a, const mat_t *b, mat_t *out);

#endif /* MAT_ARITH_H */