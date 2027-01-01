#ifndef MAT_CORE_H
#define MAT_CORE_H

#include <stdbool.h>

#include "mat_types.h"

/* Packed matrix over data, which must hold at least rows * cols elements. */
mat_t mat_init(size_t rows, size_t cols, mat_real_t *data);
mat_real_t mat_get(const mat_t *m, size_t r, size_t c);
void mat_set(mat_t *m, size_t r, size_t c, mat_real_t value);

/* Sets every element to value. */
mat_status_t mat_fill(mat_t *m, mat_real_t value);
mat_status_t mat_identity(mat_t *m);

/* dst = src. Copying from a view (e.g. a transpose) into a packed dst packs it. */
mat_status_t mat_copy(const mat_t *src, mat_t *dst);

/*
 * out = fn(a), element by element. out may be a, but not a
 * view of the same data with different strides.
 */
mat_status_t mat_apply(const mat_t *a, mat_real_t (*fn)(mat_real_t), mat_t *out);

/*
 * Makes out a view of the rows x cols block of m that starts at (r, c). No data
 * is copied, so writing to out also changes m. out does not need to be
 * initialised first.
 */
mat_status_t mat_block(const mat_t *m, size_t r, size_t c, size_t rows, size_t cols, mat_t *out);

bool mat_approx_equal(const mat_t *a, const mat_t *b, mat_real_t tol);
void mat_print(const mat_t *m);

#endif /* MAT_CORE_H */
