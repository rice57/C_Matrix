#include <assert.h>
#include <stdio.h>

#include "mat_core.h"
#include "mat_internal.h"

mat_t mat_init(size_t rows, size_t cols, mat_real_t *data)
{
    mat_t m = {rows, cols, cols, 1, data};
    return m;
}

// is this optimal for speed, probably not but ...
mat_real_t mat_get(const mat_t *m, size_t r, size_t c)
{
    assert(r < m->rows && c < m->cols);
    return m->data[r * m->rstr + c * m->cstr];
}

void mat_set(mat_t *m, size_t r, size_t c, mat_real_t value)
{
    assert(r < m->rows && c < m->cols);
    m->data[r * m->rstr + c * m->cstr] = value;
}

mat_status_t mat_fill(mat_t *m, mat_real_t value)
{
    if (!m || !m->data)
    {
        return MAT_ERR_NULL;
    }

    for (size_t i = 0; i < m->rows; i++)
    {
        for (size_t j = 0; j < m->cols; j++)
        {
            m->data[i * m->rstr + j * m->cstr] = value;
        }
    }
    return MAT_OK;
}

mat_status_t mat_identity(mat_t *m)
{
    if (!m || !m->data)
    {
        return MAT_ERR_NULL;
    }
    if (m->rows != m->cols)
    {
        return MAT_ERR_DIM;
    }

    for (size_t i = 0; i < m->rows; i++)
    {
        for (size_t j = 0; j < m->cols; j++)
        {
            m->data[i * m->rstr + j * m->cstr] = (i == j) ? 1 : 0;
        }
    }
    return MAT_OK;
}

mat_status_t mat_copy(const mat_t *src, mat_t *dst)
{
    if (!src || !dst || !src->data || !dst->data)
    {
        return MAT_ERR_NULL;
    }
    if (src->rows != dst->rows || src->cols != dst->cols)
    {
        return MAT_ERR_DIM;
    }
    if (mat_unsafe_alias(src, dst))
    {
        return MAT_ERR_ALIAS;
    }

    // not memcpy, as either matrix may be a view with gaps between elements
    for (size_t i = 0; i < src->rows; i++)
    {
        for (size_t j = 0; j < src->cols; j++)
        {
            dst->data[i * dst->rstr + j * dst->cstr] = src->data[i * src->rstr + j * src->cstr];
        }
    }
    return MAT_OK;
}

mat_status_t mat_apply(const mat_t *a, mat_real_t (*fn)(mat_real_t), mat_t *out)
{
    if (!a || !fn || !out || !a->data || !out->data)
    {
        return MAT_ERR_NULL;
    }
    if (a->rows != out->rows || a->cols != out->cols)
    {
        return MAT_ERR_DIM;
    }
    if (mat_unsafe_alias(a, out))
    {
        return MAT_ERR_ALIAS;
    }

    for (size_t i = 0; i < a->rows; i++)
    {
        for (size_t j = 0; j < a->cols; j++)
        {
            out->data[i * out->rstr + j * out->cstr] = fn(a->data[i * a->rstr + j * a->cstr]);
        }
    }
    return MAT_OK;
}

mat_status_t mat_block(const mat_t *m, size_t r, size_t c, size_t rows, size_t cols, mat_t *out)
{
    if (!m || !out || !m->data)
    {
        return MAT_ERR_NULL;
    }
    // written this way round because r + rows could overflow
    if (rows > m->rows || r > m->rows - rows || cols > m->cols || c > m->cols - cols)
    {
        return MAT_ERR_DIM;
    }

    const mat_t block = {rows, cols, m->rstr, m->cstr, &m->data[r * m->rstr + c * m->cstr]};
    *out = block;
    return MAT_OK;
}

bool mat_approx_equal(const mat_t *a, const mat_t *b, mat_real_t tol)
{
    if (!a || !b || !a->data || !b->data || a->rows != b->rows || a->cols != b->cols)
    {
        return false;
    }

    for (size_t i = 0; i < a->rows; i++)
    {
        for (size_t j = 0; j < a->cols; j++)
        {
            const mat_real_t x = a->data[i * a->rstr + j * a->cstr];
            const mat_real_t y = b->data[i * b->rstr + j * b->cstr];
            const mat_real_t diff = (x > y) ? x - y : y - x;

            // x != y lets equal infinities pass, !(diff <= tol) makes NaN fail
            if (x != y && !(diff <= tol))
            {
                return false;
            }
        }
    }
    return true;
}

void mat_print(const mat_t *m)
{
    for (size_t i = 0; i < m->rows; i++)
    {
        for (size_t j = 0; j < m->cols; j++)
        {
            printf("%g ", m->data[i * m->rstr + j * m->cstr]);
        }
        printf("\n");
    }
}
