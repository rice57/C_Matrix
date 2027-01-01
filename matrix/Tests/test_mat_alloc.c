#include <stdint.h>
#include <stdio.h>

#include "mat_alloc.h"
#include "mat_arith.h"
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

static int all_equal(const mat_t *m, mat_real_t value)
{
    for (size_t r = 0; r < m->rows; r++) {
        for (size_t c = 0; c < m->cols; c++) {
            if (m->data[r * m->rstr + c * m->cstr] != value) {
                return 0;
            }
        }
    }
    return 1;
}

static int is_zeroed(const mat_t *m)
{
    return m->rows == 0 && m->cols == 0 && m->rstr == 0 && m->cstr == 0 && m->data == NULL;
}

static void test_create(void)
{
    mat_t m;

    CHECK(mat_create(2, 3, &m) == MAT_OK);
    CHECK(m.rows == 2 && m.cols == 3 && m.rstr == 3 && m.cstr == 1);
    CHECK(m.data != NULL);
    mat_destroy(&m);

    /* Memory that was used before must come back as zeros too. */
    for (int i = 0; i < 20; i++) {
        CHECK(mat_create(8, 8, &m) == MAT_OK);
        CHECK(all_equal(&m, 0));
        CHECK(mat_fill(&m, 7) == MAT_OK);
        mat_destroy(&m);
    }
}

/* About 3 MB as float: 1000 MNIST images, more than a typical Windows stack. */
static void test_large(void)
{
    mat_t m;
    mat_t last_row;

    CHECK(mat_create(1000, 784, &m) == MAT_OK);
    if (!m.data) {
        return;
    }
    CHECK(mat_fill(&m, 1) == MAT_OK);
    CHECK(mat_block(&m, 999, 0, 1, 784, &last_row) == MAT_OK);
    CHECK(mat_fill(&last_row, 2) == MAT_OK);
    CHECK(mat_get(&m, 998, 783) == 1);
    CHECK(mat_get(&m, 999, 0) == 2);
    CHECK(mat_get(&m, 999, 783) == 2);
    mat_destroy(&m);
}

/* Heap matrices, stack matrices and views all work together. */
static void test_with_other_functions(void)
{
    mat_real_t x_buf[] = {1, 2, 3, 4, 5, 6};
    const mat_real_t expected_buf[] = {15, 33, 33, 78};     /* x * xT + 1 */

    mat_t x = mat_init(2, 3, x_buf);
    mat_t xt, out;

    CHECK(mat_create(2, 3, &xt) == MAT_OK);
    CHECK(mat_create(2, 2, &out) == MAT_OK);
    if (xt.data && out.data) {
        CHECK(mat_copy(&x, &xt) == MAT_OK);
        CHECK(mat_trans(&xt) == MAT_OK);
        CHECK(mat_mult(&x, &xt, &out) == MAT_OK);

        mat_real_t one = 1;
        mat_t ones = {2, 2, 0, 0, &one};
        CHECK(mat_add(&out, &ones, &out) == MAT_OK);
        for (size_t i = 0; i < 4; i++) {
            CHECK(out.data[i] == expected_buf[i]);
        }
    }

    /* Transposing swaps strides but not the pointer, so this is still safe. */
    mat_destroy(&xt);
    mat_destroy(&out);
}

static void test_destroy(void)
{
    mat_t m;

    CHECK(mat_create(2, 2, &m) == MAT_OK);
    mat_destroy(&m);
    CHECK(is_zeroed(&m));
    CHECK(mat_fill(&m, 1) == MAT_ERR_NULL);     /* use after destroy is caught */
    mat_destroy(&m);                            /* destroying twice does nothing */
    mat_destroy(NULL);
}

static void test_errors(void)
{
    mat_real_t buf[1];
    const mat_t old = {1, 1, 1, 1, buf};
    mat_t m;

    CHECK(mat_create(2, 2, NULL) == MAT_ERR_NULL);

    /* m starts with old values each time, to check that errors zero it. */
    m = old;
    CHECK(mat_create(0, 3, &m) == MAT_ERR_DIM);
    CHECK(is_zeroed(&m));
    m = old;
    CHECK(mat_create(3, 0, &m) == MAT_ERR_DIM);
    CHECK(is_zeroed(&m));

    /* rows * cols overflows and wraps around to 0 */
    m = old;
    CHECK(mat_create(SIZE_MAX / 2 + 1, 2, &m) == MAT_ERR_DIM);
    CHECK(is_zeroed(&m));
    /* rows * cols fits, but the size in bytes does not */
    m = old;
    CHECK(mat_create(SIZE_MAX / 2, 1, &m) == MAT_ERR_DIM);
    CHECK(is_zeroed(&m));
    /* a valid size, but far more memory than any machine has */
    m = old;
    CHECK(mat_create(SIZE_MAX / 16, 1, &m) == MAT_ERR_ALLOC);
    CHECK(is_zeroed(&m));

    mat_destroy(&m);    /* safe after a failed create */
}

int main(void)
{
    test_create();
    test_large();
    test_with_other_functions();
    test_destroy();
    test_errors();

    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures != 0;
}
