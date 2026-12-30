#include "mat_trans.h"

mat_status_t mat_trans(mat_t *m)
{
    if (!m || !m->data) 
    {
        return MAT_ERR_NULL;
    }

    // felt fancy today
    m->rows = m->rows ^ m->cols;
    m->cols = m->rows ^ m->cols;
    m->rows = m->rows ^ m->cols;

    m->rstr = m->rstr ^ m->cstr;
    m->cstr = m->rstr ^ m->cstr;
    m->rstr = m->rstr ^ m->cstr;

    return MAT_OK;
}