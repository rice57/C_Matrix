#ifndef MAT_TRANS_H
#define MAT_TRANS_H

#include "mat_types.h"

/*
 * Transposes m by swapping its shape and strides. 
 * To keep the original transpose a copy:
 *   mat_t a_t = a;
 *   mat_trans(&a_t);
 */
mat_status_t mat_trans(mat_t *m);

#endif /* MAT_TRANS_H */
