#ifndef MAT_ALLOC_H
#define MAT_ALLOC_H

#include "mat_types.h"

/*
 * Heap allocated matrices
 */

/*
 * Allocates a rows x cols matrix with every element set to 0. Free it with
 * mat_destroy.
 *
 * out must not already own memory, as its old pointer is overwritten. On error
 * out is zeroed, so calling mat_destroy on it is still safe.
 */
mat_status_t mat_create(size_t rows, size_t cols, mat_t *out);

/*
 * Frees a matrix made by mat_create and zeroes m, so using it again gives
 * MAT_ERR_NULL. Does nothing if m is NULL or was already destroyed.
 *
 * Never call this on a view (e.g. from mat_block), a second copy of the same
 * mat_t, or a matrix over your own buffer. Views and copies of m can't be used
 * after this either.
 */
void mat_destroy(mat_t *m);

#endif /* MAT_ALLOC_H */
