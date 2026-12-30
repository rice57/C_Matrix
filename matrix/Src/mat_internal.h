#ifndef MAT_INTERNAL_H
#define MAT_INTERNAL_H

// ngl just asked ai to refactor parts of code for me
/* Helpers shared by the library's .c files. */

#include "mat_types.h"

/*
 * Neither check below catches views that partly overlap but start at different
 * addresses.
 */

/*
 * For operations that read an input element after writing to out, such as
 * mat_mult: out must not share data with an input at all.
 */
static inline int mat_shares_data(const mat_t *in, const mat_t *out)
{
    return in->data == out->data;
}

/*
 * For elementwise operations, such as mat_add: writing over an input is fine if
 * the strides match, as each element is read just before it is overwritten.
 * With different strides (e.g. a transposed view of the same data) elements
 * would be overwritten before they are read.
 */
static inline int mat_unsafe_alias(const mat_t *in, const mat_t *out)
{
    return mat_shares_data(in, out) && (in->rstr != out->rstr || in->cstr != out->cstr);
}

#endif /* MAT_INTERNAL_H */
