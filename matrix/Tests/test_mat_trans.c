#include <stdio.h>

#include "mat_core.h"
#include "mat_mult.h"
#include "mat_trans.h"

static int failures = 0;

/* Not assert(): that compiles to nothing in Release builds. */
#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
            failures++;                                               \
        }                                                             \
    } while (0)

/* True if t is the transpose of m, element by element. */
static int is_transpose(const mat_t *m, const mat_t *t)
{
    if (t->rows != m->cols || t->cols != m->rows) {
        return 0;
    }
    for (size_t r = 0; r < m->rows; r++) {
        for (size_t c = 0; c < m->cols; c++) {
            if (t->data[c * t->rstr + r * t->cstr] != m->data[r * m->rstr + c * m->cstr]) {
                return 0;
            }
        }
    }
    return 1;
}

static void test_shapes(void)
{
    mat_real_t buf[] = { 1,  2,  3,  4,
                         5,  6,  7,  8,
                         9, 10, 11, 12};
    mat_t cases[] = {
        mat_init(3, 3, buf),        /* square */
        mat_init(3, 4, buf),        /* wide */
        mat_init(4, 3, buf),        /* tall */
        mat_init(1, 4, buf),        /* single row */
        {2, 3, 4, 1, &buf[5]},      /* block of a 3x4 */
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const mat_t m = cases[i];
        mat_t t = m;

        CHECK(mat_trans(&t) == MAT_OK);
        CHECK(is_transpose(&m, &t));

        /* Transposing twice gives back the original. */
        CHECK(mat_trans(&t) == MAT_OK);
        CHECK(t.rows == m.rows && t.cols == m.cols);
        CHECK(t.rstr == m.rstr && t.cstr == m.cstr && t.data == m.data);
    }
}

static void test_mult_by_own_transpose(void)
{
    mat_real_t a_buf[] = {1, 2, 3,
                          4, 5, 6};
    mat_real_t out_buf[4];

    mat_t a = mat_init(2, 3, a_buf);
    mat_t a_t = a;
    mat_t out = mat_init(2, 2, out_buf);

    CHECK(mat_trans(&a_t) == MAT_OK);
    CHECK(mat_mult(&a, &a_t, &out) == MAT_OK);
    CHECK(out_buf[0] == 14 && out_buf[1] == 32);
    CHECK(out_buf[2] == 32 && out_buf[3] == 77);
}

static void test_errors(void)
{
    mat_t no_data = mat_init(2, 3, NULL);

    CHECK(mat_trans(NULL) == MAT_ERR_NULL);
    CHECK(mat_trans(&no_data) == MAT_ERR_NULL);
}

int main(void)
{
    test_shapes();
    test_mult_by_own_transpose();
    test_errors();

    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures != 0;
}
