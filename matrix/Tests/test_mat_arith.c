#include <stdio.h>

#include "mat_arith.h"
#include "mat_trans.h"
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

static const mat_real_t sum[] = {11, 22, 33, 44, 55, 66};
static const mat_real_t diff[] = {-9, -18, -27, -36, -45, -54};

static void test_packed(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t b_buf[] = {10, 20, 30, 40, 50, 60};
    mat_real_t out_buf[6];

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(2, 3, b_buf);
    mat_t out = mat_init(2, 3, out_buf);

    CHECK(mat_add(&a, &b, &out) == MAT_OK);
    CHECK(equals(&out, sum));
    CHECK(mat_sub(&a, &b, &out) == MAT_OK);
    CHECK(equals(&out, diff));
}

static void test_views(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t bt_buf[] = {10, 40, 20, 50, 30, 60};     /* b stored transposed */
    mat_real_t out_buf[] = {99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99};
    /* Only the 2x3 block may change, not the elements around it. */
    const mat_real_t sum_in_block[] = {99, 99, 99, 99,
                                       99, 11, 22, 33,
                                       99, 44, 55, 66};
    const mat_real_t diff_in_block[] = {99,  99,  99,  99,
                                        99,  -9, -18, -27,
                                        99, -36, -45, -54};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = {2, 3, 1, 2, bt_buf};
    mat_t out = {2, 3, 4, 1, &out_buf[5]};
    mat_t whole = mat_init(3, 4, out_buf);

    CHECK(mat_add(&a, &b, &out) == MAT_OK);
    CHECK(equals(&whole, sum_in_block));
    CHECK(mat_sub(&a, &b, &out) == MAT_OK);
    CHECK(equals(&whole, diff_in_block));
}

static void test_in_place(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t b_buf[] = {10, 20, 30, 40, 50, 60};
    const mat_real_t a_orig[] = {1, 2, 3, 4, 5, 6};
    const mat_real_t doubled[] = {2, 4, 6, 8, 10, 12};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(2, 3, b_buf);

    CHECK(mat_add(&a, &b, &a) == MAT_OK);   /* a = a + b */
    CHECK(equals(&a, sum));
    CHECK(mat_sub(&a, &b, &a) == MAT_OK);   /* a = a - b */
    CHECK(equals(&a, a_orig));
    CHECK(mat_sub(&a, &b, &b) == MAT_OK);   /* b = a - b */
    CHECK(equals(&b, diff));
    CHECK(mat_add(&a, &a, &a) == MAT_OK);   /* a = a + a */
    CHECK(equals(&a, doubled));
}

static void test_unsafe_alias(void)
{
    mat_real_t q_buf[] = {1, 2, 3, 4};
    const mat_real_t untouched[] = {1, 2, 3, 4};

    /* Same data but different strides: elements would be overwritten early. */
    mat_t q = mat_init(2, 2, q_buf);
    mat_t q_t = q;
    CHECK(mat_trans(&q_t) == MAT_OK);

    CHECK(mat_add(&q, &q_t, &q) == MAT_ERR_ALIAS);
    CHECK(mat_add(&q_t, &q, &q) == MAT_ERR_ALIAS);
    CHECK(mat_sub(&q, &q_t, &q) == MAT_ERR_ALIAS);
    CHECK(mat_sub(&q_t, &q, &q) == MAT_ERR_ALIAS);
    CHECK(mat_scale(&q_t, 2, &q) == MAT_ERR_ALIAS);
    CHECK(mat_add_scale(&q, &q_t, 2, &q) == MAT_ERR_ALIAS);
    CHECK(mat_add_scale(&q_t, &q, 2, &q) == MAT_ERR_ALIAS);
    CHECK(mat_hadamard_prod(&q, &q_t, &q) == MAT_ERR_ALIAS);
    CHECK(mat_hadamard_prod(&q_t, &q, &q) == MAT_ERR_ALIAS);
    CHECK(equals(&q, untouched));
}

static void test_scale(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t at_buf[] = {1, 4, 2, 5, 3, 6};           /* a stored transposed */
    mat_real_t out_buf[] = {99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99};
    const mat_real_t scaled[] = {-2, -4, -6, -8, -10, -12};
    const mat_real_t scaled_in_block[] = {99, 99,  99,  99,
                                          99, -2,  -4,  -6,
                                          99, -8, -10, -12};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t a_view = {2, 3, 1, 2, at_buf};
    mat_t block = {2, 3, 4, 1, &out_buf[5]};
    mat_t whole = mat_init(3, 4, out_buf);

    CHECK(mat_scale(&a_view, -2, &block) == MAT_OK);
    CHECK(equals(&whole, scaled_in_block));
    CHECK(mat_scale(&a, -2, &a) == MAT_OK);             /* in place */
    CHECK(equals(&a, scaled));
}

static void test_add_scale(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t b_buf[] = {10, 20, 30, 40, 50, 60};
    mat_real_t bt_buf[] = {10, 40, 20, 50, 30, 60};     /* b stored transposed */
    mat_real_t out_buf[] = {99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99};
    const mat_real_t expected[] = {-19, -38, -57, -76, -95, -114};      /* a - 2b */
    const mat_real_t expected_in_block[] = {99,  99,  99,   99,
                                            99, -19, -38,  -57,
                                            99, -76, -95, -114};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(2, 3, b_buf);
    mat_t b_view = {2, 3, 1, 2, bt_buf};
    mat_t block = {2, 3, 4, 1, &out_buf[5]};
    mat_t whole = mat_init(3, 4, out_buf);

    CHECK(mat_add_scale(&a, &b_view, -2, &block) == MAT_OK);
    CHECK(equals(&whole, expected_in_block));
    CHECK(mat_add_scale(&a, &b, -2, &a) == MAT_OK);     /* in place, like a weight update */
    CHECK(equals(&a, expected));
}

static void test_hadamard_prod(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t b_buf[] = {10, 20, 30, 40, 50, 60};
    mat_real_t bt_buf[] = {10, 40, 20, 50, 30, 60};     /* b stored transposed */
    mat_real_t out_buf[] = {99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99};
    const mat_real_t expected[] = {10, 40, 90, 160, 250, 360};
    const mat_real_t expected_in_block[] = {99,  99,  99,  99,
                                            99,  10,  40,  90,
                                            99, 160, 250, 360};
    const mat_real_t b_squared[] = {100, 400, 900, 1600, 2500, 3600};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(2, 3, b_buf);
    mat_t b_view = {2, 3, 1, 2, bt_buf};
    mat_t block = {2, 3, 4, 1, &out_buf[5]};
    mat_t whole = mat_init(3, 4, out_buf);

    CHECK(mat_hadamard_prod(&a, &b_view, &block) == MAT_OK);
    CHECK(equals(&whole, expected_in_block));
    CHECK(mat_hadamard_prod(&a, &b, &a) == MAT_OK);     /* in place, like dZ = dA * f'(Z) */
    CHECK(equals(&a, expected));
    CHECK(mat_hadamard_prod(&b, &b, &b) == MAT_OK);     /* b = b * b */
    CHECK(equals(&b, b_squared));
}

static void test_sum_rows(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t out_buf[] = {99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99};
    const mat_real_t sums[] = {5, 7, 9};
    const mat_real_t sums_transposed[] = {6, 15};
    const mat_real_t sums_in_column[] = {99, 5, 99, 99,
                                         99, 7, 99, 99,
                                         99, 9, 99, 99};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t a_t = {3, 2, 1, 3, a_buf};
    mat_t column = {1, 3, 1, 4, &out_buf[1]};   /* a column, viewed as a row */
    mat_t whole = mat_init(3, 4, out_buf);
    mat_t out = mat_init(1, 3, out_buf);
    mat_t out_t = mat_init(1, 2, out_buf);

    /* out starts with old values each time, so these also check it is cleared. */
    CHECK(mat_sum_rows(&a, &column) == MAT_OK);
    CHECK(equals(&whole, sums_in_column));
    CHECK(mat_sum_rows(&a, &out) == MAT_OK);
    CHECK(equals(&out, sums));
    CHECK(mat_sum_rows(&a_t, &out_t) == MAT_OK);
    CHECK(equals(&out_t, sums_transposed));
}

static void test_errors(void)
{
    mat_real_t buf[6] = {0};
    mat_real_t out_buf[] = {1, 2, 3, 4, 5, 6};
    const mat_real_t untouched[] = {1, 2, 3, 4, 5, 6};

    mat_t a = mat_init(2, 3, buf);
    mat_t bad = mat_init(3, 2, buf);
    mat_t no_data = mat_init(2, 3, NULL);
    mat_t out = mat_init(2, 3, out_buf);
    mat_t out_bad = mat_init(3, 2, out_buf);
    mat_t out_row = mat_init(1, 3, out_buf);
    mat_t own_row = mat_init(1, 3, buf);

    CHECK(mat_add(NULL, &a, &out) == MAT_ERR_NULL);
    CHECK(mat_add(&a, &no_data, &out) == MAT_ERR_NULL);
    CHECK(mat_add(&a, &bad, &out) == MAT_ERR_DIM);
    CHECK(mat_add(&a, &a, &out_bad) == MAT_ERR_DIM);

    CHECK(mat_sub(NULL, &a, &out) == MAT_ERR_NULL);
    CHECK(mat_sub(&a, &no_data, &out) == MAT_ERR_NULL);
    CHECK(mat_sub(&a, &bad, &out) == MAT_ERR_DIM);
    CHECK(mat_sub(&a, &a, &out_bad) == MAT_ERR_DIM);

    CHECK(mat_scale(NULL, 2, &out) == MAT_ERR_NULL);
    CHECK(mat_scale(&a, 2, &no_data) == MAT_ERR_NULL);
    CHECK(mat_scale(&a, 2, &out_bad) == MAT_ERR_DIM);

    CHECK(mat_add_scale(NULL, &a, 2, &out) == MAT_ERR_NULL);
    CHECK(mat_add_scale(&a, &no_data, 2, &out) == MAT_ERR_NULL);
    CHECK(mat_add_scale(&a, &bad, 2, &out) == MAT_ERR_DIM);
    CHECK(mat_add_scale(&a, &a, 2, &out_bad) == MAT_ERR_DIM);

    CHECK(mat_hadamard_prod(NULL, &a, &out) == MAT_ERR_NULL);
    CHECK(mat_hadamard_prod(&a, &no_data, &out) == MAT_ERR_NULL);
    CHECK(mat_hadamard_prod(&a, &bad, &out) == MAT_ERR_DIM);
    CHECK(mat_hadamard_prod(&bad, &a, &out) == MAT_ERR_DIM);
    CHECK(mat_hadamard_prod(&a, &a, &out_bad) == MAT_ERR_DIM);

    CHECK(mat_sum_rows(NULL, &out_row) == MAT_ERR_NULL);
    CHECK(mat_sum_rows(&no_data, &out_row) == MAT_ERR_NULL);
    CHECK(mat_sum_rows(&a, &out) == MAT_ERR_DIM);       /* out must have 1 row */
    CHECK(mat_sum_rows(&bad, &out_row) == MAT_ERR_DIM);
    /* out is cleared before a is read, so it can't be a's own first row. */
    CHECK(mat_sum_rows(&a, &own_row) == MAT_ERR_ALIAS);

    CHECK(equals(&out, untouched));
}

int main(void)
{
    test_packed();
    test_views();
    test_in_place();
    test_unsafe_alias();
    test_scale();
    test_add_scale();
    test_hadamard_prod();
    test_sum_rows();
    test_errors();

    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures != 0;
}
