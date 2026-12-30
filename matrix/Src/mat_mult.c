#include "mat_mult.h"
#include "mat_internal.h"

mat_status_t mat_mult(const mat_t *a, const mat_t *b, mat_t *out)
{
    if (!a || !b || !out || !a->data || !b->data || !out->data) 
    {
        return MAT_ERR_NULL;
    }
    if (a->cols != b->rows || out->rows != a->rows || out->cols != b->cols) 
    {
        return MAT_ERR_DIM;
    }
    if (mat_shares_data(a, out) || mat_shares_data(b, out)) 
    {
        return MAT_ERR_ALIAS;
    }

    // contiguous be like happy
    const int unit_stride = (b->cstr == 1 && out->cstr == 1);

    for (size_t i = 0; i < a->rows; i++) 
    {
        const mat_real_t *a_row = &a->data[i * a->rstr]; // ith row of a
        mat_real_t *out_row = &out->data[i * out->rstr]; // ith row of out
        //mat_real_t *restrict out_row = &out->data[i * out->rstr];
        
        for (size_t j = 0; j < out->cols; j++) 
        {
            out_row[j * out->cstr] = 0; // set to 0
        }

        for (size_t k = 0; k < a->cols; k++)  
        {
            const mat_real_t a_ik = a_row[k * a->cstr];         // element (i, k) of a - this copy may be redundant but can help compiler optimization not too sure though
            const mat_real_t *b_row = &b->data[k * b->rstr];    // kth row of b

            // current element of mat a is multiplied with the entire row of mat b and accumulated into the output matrix 
            if (unit_stride) // fast path
            {
                for (size_t z = 0; z < b->cols; z++)
                {
                    out_row[z] += a_ik * b_row[z];              // accumulate
                }
            }
            else
            {
                for (size_t z = 0; z < b->cols; z++)
                {
                    out_row[z * out->cstr] += a_ik * b_row[z * b->cstr];
                }
            }
        }
    }

    return MAT_OK;
}
