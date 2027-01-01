#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "mat_core.h"

static int failures = 0;

/* Not assert(): that compiles to nothing in Release builds. */
#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
            failures++;                                               \
        }                                                             \
    } while (0)

/* Exact comparison is fine: all test values are small integers. */
static int equals(const mat_t *m, const mat_real_t *expected)
{
    for (size_t r = 0; r < m->rows; r++) {
        for (size_t c = 0; c < m->cols; c++) {
            if (m->data[r * m->rstr + c * m->cstr] != expected[r * m->cols + c]) {
                return 0;
            }
        }
    }
    return 1;
}

static mat_real_t relu(mat_real_t x)
{
    return x > 0 ? x : 0;
}

static void test_init_get_set(void)
{
    mat_real_t buf[] = {1, 2, 3, 4, 5, 6};
    const mat_real_t after_set[] = {1, 2, 3, 4, 5, 60};

    mat_t m = mat_init(2, 3, buf);
    mat_t m_t = {3, 2, 1, 3, buf};

    CHECK(m.rows == 2 && m.cols == 3 && m.rstr == 3 && m.cstr == 1 && m.data == buf);
    CHECK(mat_get(&m, 1, 0) == 4);
    CHECK(mat_get(&m_t, 1, 0) == 2);
    mat_set(&m_t, 2, 1, 60);
    CHECK(equals(&m, after_set));
}

static void test_block(void)
{
    mat_real_t buf[] = {1,  2,  3,  4,
                        5,  6,  7,  8,
                        9, 10, 11, 12};
    const mat_real_t middle[] = {6, 7, 10, 11};
    const mat_real_t middle_t[] = {6, 10, 7, 11};
    const mat_real_t corner[] = {11};

    mat_t m = mat_init(3, 4, buf);
    mat_t m_t = {4, 3, 1, 4, buf};
    mat_t b;

    CHECK(mat_block(&m, 1, 1, 2, 2, &b) == MAT_OK);
    CHECK(b.rows == 2 && b.cols == 2 && equals(&b, middle));
    /* A block of a block, writing over its own struct. */
    CHECK(mat_block(&b, 1, 1, 1, 1, &b) == MAT_OK);
    CHECK(b.rows == 1 && b.cols == 1 && equals(&b, corner));
    CHECK(mat_block(&m_t, 1, 1, 2, 2, &b) == MAT_OK);
    CHECK(equals(&b, middle_t));
    CHECK(mat_block(&m, 0, 0, 3, 4, &b) == MAT_OK);
    CHECK(equals(&b, buf));

    CHECK(mat_block(&m, 2, 0, 2, 1, &b) == MAT_ERR_DIM);
    CHECK(mat_block(&m, 0, 3, 1, 2, &b) == MAT_ERR_DIM);
    CHECK(mat_block(&m, 0, 0, 4, 1, &b) == MAT_ERR_DIM);
    CHECK(mat_block(&m, SIZE_MAX, 0, 1, 1, &b) == MAT_ERR_DIM);
    CHECK(mat_block(&m, 0, SIZE_MAX, 1, 1, &b) == MAT_ERR_DIM);
    CHECK(mat_block(NULL, 0, 0, 1, 1, &b) == MAT_ERR_NULL);
    CHECK(mat_block(&m, 0, 0, 1, 1, NULL) == MAT_ERR_NULL);
}

static void test_fill_identity(void)
{
    mat_real_t buf[] = {9, 9, 9, 9,
                        9, 9, 9, 9,
                        9, 9, 9, 9};
    /* Only the block may change, not the elements around it. */
    const mat_real_t filled[] = {9, 9, 9, 9,
                                 9, 5, 5, 9,
                                 9, 5, 5, 9};
    const mat_real_t identity[] = {9, 9, 9, 9,
                                   9, 1, 0, 9,
                                   9, 0, 1, 9};

    mat_t whole = mat_init(3, 4, buf);
    mat_t block;
    mat_t no_data = mat_init(2, 2, NULL);

    CHECK(mat_block(&whole, 1, 1, 2, 2, &block) == MAT_OK);
    CHECK(mat_fill(&block, 5) == MAT_OK);
    CHECK(equals(&whole, filled));
    CHECK(mat_identity(&block) == MAT_OK);
    CHECK(equals(&whole, identity));

    CHECK(mat_identity(&whole) == MAT_ERR_DIM);
    CHECK(mat_fill(NULL, 0) == MAT_ERR_NULL);
    CHECK(mat_fill(&no_data, 0) == MAT_ERR_NULL);
    CHECK(mat_identity(NULL) == MAT_ERR_NULL);
    CHECK(mat_identity(&no_data) == MAT_ERR_NULL);
}

static void test_copy(void)
{
    mat_real_t src_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t dst_buf[6];
    mat_real_t sq_buf[] = {1, 2, 3, 4};
    const mat_real_t transposed[] = {1, 4, 2, 5, 3, 6};

    mat_t src = mat_init(2, 3, src_buf);
    mat_t src_t = {3, 2, 1, 3, src_buf};
    mat_t dst = mat_init(2, 3, dst_buf);
    mat_t dst_t = mat_init(3, 2, dst_buf);
    mat_t sq = mat_init(2, 2, sq_buf);
    mat_t sq_t = {2, 2, 1, 2, sq_buf};

    CHECK(mat_copy(&src, &dst) == MAT_OK);
    CHECK(equals(&dst, src_buf));
    CHECK(mat_copy(&src_t, &dst_t) == MAT_OK);      /* packs the transpose */
    CHECK(equals(&dst_t, transposed));

    CHECK(mat_copy(&src, &dst_t) == MAT_ERR_DIM);
    CHECK(mat_copy(&sq_t, &sq) == MAT_ERR_ALIAS);
    CHECK(mat_copy(NULL, &dst) == MAT_ERR_NULL);
    CHECK(mat_copy(&src, NULL) == MAT_ERR_NULL);
}

static void test_apply(void)
{
    mat_real_t a_buf[] = {-1, 2, -3, 4, -5, 6};
    mat_real_t out_buf[6];
    mat_real_t sq_buf[] = {1, 2, 3, 4};
    const mat_real_t expected[] = {0, 2, 0, 4, 0, 6};
    const mat_real_t expected_t[] = {0, 4, 2, 0, 0, 6};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t a_t = {3, 2, 1, 3, a_buf};
    mat_t out = mat_init(2, 3, out_buf);
    mat_t out_t = mat_init(3, 2, out_buf);
    mat_t sq = mat_init(2, 2, sq_buf);
    mat_t sq_t = {2, 2, 1, 2, sq_buf};

    CHECK(mat_apply(&a, relu, &out) == MAT_OK);
    CHECK(equals(&out, expected));
    CHECK(mat_apply(&a_t, relu, &out_t) == MAT_OK);
    CHECK(equals(&out_t, expected_t));
    CHECK(mat_apply(&a, relu, &a) == MAT_OK);       /* in place */
    CHECK(equals(&a, expected));

    CHECK(mat_apply(&a, relu, &out_t) == MAT_ERR_DIM);
    CHECK(mat_apply(&sq_t, relu, &sq) == MAT_ERR_ALIAS);
    CHECK(mat_apply(&a, NULL, &out) == MAT_ERR_NULL);
    CHECK(mat_apply(NULL, relu, &out) == MAT_ERR_NULL);
}

static void test_approx_equal(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4};
    mat_real_t b_buf[] = {1, 2, 3, 4};
    mat_real_t at_buf[] = {1, 3, 2, 4};             /* a stored transposed */

    mat_t a = mat_init(2, 2, a_buf);
    mat_t b = mat_init(2, 2, b_buf);
    mat_t a_view = {2, 2, 1, 2, at_buf};
    mat_t row = mat_init(1, 4, a_buf);

    CHECK(mat_approx_equal(&a, &b, 0));
    CHECK(mat_approx_equal(&a, &a_view, 0));
    CHECK(!mat_approx_equal(&a, &row, 100));
    CHECK(!mat_approx_equal(&a, NULL, 100));

    /* The difference must count in both directions. */
    b_buf[3] = (mat_real_t)4.25;
    CHECK(mat_approx_equal(&a, &b, (mat_real_t)0.25));
    CHECK(!mat_approx_equal(&a, &b, (mat_real_t)0.125));
    CHECK(!mat_approx_equal(&b, &a, (mat_real_t)0.125));

    b_buf[3] = (mat_real_t)NAN;
    CHECK(!mat_approx_equal(&a, &b, 100));
    CHECK(!mat_approx_equal(&b, &b, 100));

    a_buf[3] = b_buf[3] = (mat_real_t)INFINITY;
    CHECK(mat_approx_equal(&a, &b, 0));
    a_buf[3] = 4;
    CHECK(!mat_approx_equal(&a, &b, 100));
}

int main(void)
{
    test_init_get_set();
    test_block();
    test_fill_identity();
    test_copy();
    test_apply();
    test_approx_equal();

    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures != 0;
}
