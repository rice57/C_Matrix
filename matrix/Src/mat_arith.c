#include  "mat_arith.h"
#include "mat_internal.h"

mat_status_t mat_add(const mat_t *a, const mat_t *b, mat_t *out)
{
    if (!a || !b || !out || !a->data || !b->data || !out->data) 
    {
        return MAT_ERR_NULL;
    }
    if (a->cols != b->cols || a->rows != b->rows || out->cols != b->cols || out->rows != b->rows) 
    {
        return MAT_ERR_DIM;
    }
    if (mat_unsafe_alias(a, out) || mat_unsafe_alias(b, out)) 
    {
        return MAT_ERR_ALIAS;
    }

    for (size_t i = 0; i < a->rows; i++)
    {
        for (size_t j = 0; j < a->cols; j++)
        {
            out->data[i* out->rstr + j * out->cstr] = a->data[i * a->rstr + j * a->cstr] + b->data[i * b->rstr + j * b->cstr];     
        }
    }
    return MAT_OK;
}

mat_status_t mat_sub(const mat_t *a, const mat_t *b, mat_t *out)
{
    if (!a || !b || !out || !a->data || !b->data || !out->data) 
    {
        return MAT_ERR_NULL;
    }
    if (a->cols != b->cols || a->rows != b->rows || out->cols != b->cols || out->rows != b->rows) 
    {
        return MAT_ERR_DIM;
    }
    if (mat_unsafe_alias(a, out) || mat_unsafe_alias(b, out)) 
    {
        return MAT_ERR_ALIAS;
    }

    for (size_t i = 0; i < a->rows; i++)
    {
        for (size_t j = 0; j < a->cols; j++)
        {
            out->data[i* out->rstr + j * out->cstr] = a->data[i * a->rstr + j * a->cstr] - b->data[i * b->rstr + j * b->cstr];     
        }
    }
    return MAT_OK;
}