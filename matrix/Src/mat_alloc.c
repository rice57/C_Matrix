#include <stdint.h>
#include <stdlib.h>

#include "mat_alloc.h"
#include "mat_core.h"

mat_status_t mat_create(size_t rows, size_t cols, mat_t *out)
{
    if (!out)
    {
        return MAT_ERR_NULL;
    }
    *out = (mat_t){0};

    /* The second part catches sizes where the total byte count would overflow. */
    if (rows == 0 || cols == 0 || cols > SIZE_MAX / sizeof(mat_real_t) / rows)
    {
        return MAT_ERR_DIM;
    }

    mat_real_t *data = calloc(rows * cols, sizeof *data);
    if (!data)
    {
        return MAT_ERR_ALLOC;
    }

    *out = mat_init(rows, cols, data);
    return MAT_OK;
}

void mat_destroy(mat_t *m)
{
    if (!m)
    {
        return;
    }
    free(m->data);
    *m = (mat_t){0};
}
