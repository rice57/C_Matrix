#ifndef MAT_MULT_H
#define MAT_MULT_H

#include "mat_types.h"

/*
 * out = a * b
 *
 * Partial overlap is not checked.
 * On error out is left untouched.
 */
mat_status_t mat_mult(const mat_t *a, const mat_t *b, mat_t *out);

#endif /* MAT_MULT_H */
