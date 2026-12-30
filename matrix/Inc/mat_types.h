#ifndef MAT_TYPES_H
#define MAT_TYPES_H

#include <stddef.h>

/* float by default, define MAT_USE_DOUBLE for double. */
#ifdef MAT_USE_DOUBLE
typedef double mat_real_t;
#else
typedef float mat_real_t;
#endif

typedef enum 
{
    MAT_OK = 0,
    MAT_ERR_NULL,   
    MAT_ERR_DIM,    /* dimensions are incompatible */
    MAT_ERR_ALIAS   /* output shares its buffer with an input */
} mat_status_t;

/*
 * No allocations: data points to a caller owned buffer. Element (r, c) is
 * data[r * rstr + c * cstr].
 *
 * A normal (packed, row major) matrix has rstr = cols and cstr = 1
 *   Other strides give a view into existing data:
 *   transpose of m:      {m.cols, m.rows, m.cstr, m.rstr, m.data}
 *   block at (r, c):     {rows, cols, m.rstr, m.cstr,
 *                         &m.data[r * m.rstr + c * m.cstr]}
 */
typedef struct 
{
    size_t rows; // consider using uint32_t cause we dont really need 4 billion rows/cols
    size_t cols;
    size_t rstr; // row stride: elements to move to go down one row
    size_t cstr; 
    mat_real_t *data;
} mat_t;

/* Packed matrix over data, which must hold at least rows * cols elements. */
static inline mat_t mat_init(size_t rows, size_t cols, mat_real_t *data)
{
    mat_t m = {rows, cols, cols, 1, data};
    return m;
}

#endif /* MAT_TYPES_H */
