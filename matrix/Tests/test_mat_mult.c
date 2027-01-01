#include <stdio.h>

#include "mat_core.h"
#include "mat_mult.h"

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

static void test_non_square(void)
{
    mat_real_t a_buf[] = {1, 2, 3,
                          4, 5, 6};
    mat_real_t b_buf[] = { 7,  8,  9, 10,
                          11, 12, 13, 14,
                          15, 16, 17, 18};
    /* Pre-filled with junk to check that mat_mult clears it. */
    mat_real_t out_buf[] = {99, 99, 99, 99, 99, 99, 99, 99};
    const mat_real_t expected[] = { 74,  80,  86,  92,
                                   173, 188, 203, 218};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(3, 4, b_buf);
    mat_t out = mat_init(2, 4, out_buf);

    CHECK(mat_mult(&a, &b, &out) == MAT_OK);
    CHECK(equals(&out, expected));
}

static void test_identity(void)
{
    mat_real_t a_buf[] = {1, -2, 3, 4};
    mat_real_t i_buf[] = {1, 0, 0, 1};
    mat_real_t out_buf[4];

    mat_t a = mat_init(2, 2, a_buf);
    mat_t identity = mat_init(2, 2, i_buf);
    mat_t out = mat_init(2, 2, out_buf);

    CHECK(mat_mult(&a, &identity, &out) == MAT_OK);
    CHECK(equals(&out, a_buf));
    CHECK(mat_mult(&identity, &a, &out) == MAT_OK);
    CHECK(equals(&out, a_buf));
}

/* Each view below describes the same product:
 *   [1 2 3]   [ 7  8]   [ 58  64]
 *   [4 5 6] * [ 9 10] = [139 154]
 *             [11 12]
 */
static const mat_real_t view_expected[] = {58, 64, 139, 154};

static void test_transposed_views(void)
{
    mat_real_t a_buf[] = {1, 2, 3, 4, 5, 6};
    mat_real_t b_buf[] = {7, 8, 9, 10, 11, 12};
    mat_real_t at_buf[] = {1, 4, 2, 5, 3, 6};       /* a stored transposed */
    mat_real_t bt_buf[] = {7, 9, 11, 8, 10, 12};    /* b stored transposed */
    mat_real_t out_buf[] = {99, 99, 99, 99};
    const mat_real_t out_transposed[] = {58, 139, 64, 154};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(3, 2, b_buf);
    mat_t a_view = {2, 3, 1, 2, at_buf};
    mat_t b_view = {3, 2, 1, 3, bt_buf};
    mat_t out = mat_init(2, 2, out_buf);
    mat_t out_view = {2, 2, 1, 2, out_buf};

    CHECK(mat_mult(&a_view, &b, &out) == MAT_OK);
    CHECK(equals(&out, view_expected));
    CHECK(mat_mult(&a, &b_view, &out) == MAT_OK);
    CHECK(equals(&out, view_expected));
    CHECK(mat_mult(&a, &b, &out_view) == MAT_OK);
    CHECK(equals(&out_view, view_expected));
    CHECK(equals(&out, out_transposed));
}

static void test_submatrix_views(void)
{
    mat_real_t a_buf[] = {0, 0, 0, 0,
                          0, 1, 2, 3,
                          0, 4, 5, 6};
    mat_real_t b_buf[] = { 7,  8, 0,
                           9, 10, 0,
                          11, 12, 0};
    mat_real_t out_buf[] = {99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99,
                            99, 99, 99, 99};
    /* Only the 2x2 block may change, not the elements around it. */
    const mat_real_t expected[] = {99,  99,  99, 99,
                                   99,  58,  64, 99,
                                   99, 139, 154, 99,
                                   99,  99,  99, 99};

    mat_t a = {2, 3, 4, 1, &a_buf[5]};
    mat_t b = {3, 2, 3, 1, b_buf};
    mat_t out = {2, 2, 4, 1, &out_buf[5]};
    mat_t whole = mat_init(4, 4, out_buf);

    CHECK(mat_mult(&a, &b, &out) == MAT_OK);
    CHECK(equals(&whole, expected));
}

static void test_errors(void)
{
    mat_real_t a_buf[6] = {0};
    mat_real_t b_buf[6] = {0};
    mat_real_t out_buf[] = {1, 2, 3, 4};
    const mat_real_t untouched[] = {1, 2, 3, 4};

    mat_t a = mat_init(2, 3, a_buf);
    mat_t b = mat_init(3, 2, b_buf);
    mat_t b_bad = mat_init(2, 3, b_buf);
    mat_t out = mat_init(2, 2, out_buf);
    mat_t out_bad = mat_init(2, 1, out_buf);
    mat_t out_alias = mat_init(2, 2, a_buf);
    mat_t no_data = mat_init(2, 2, NULL);
    mat_t square = mat_init(2, 2, a_buf);

    CHECK(mat_mult(NULL, &b, &out) == MAT_ERR_NULL);
    CHECK(mat_mult(&a, &b, &no_data) == MAT_ERR_NULL);
    CHECK(mat_mult(&a, &b_bad, &out) == MAT_ERR_DIM);
    CHECK(mat_mult(&a, &b, &out_bad) == MAT_ERR_DIM);
    CHECK(mat_mult(&a, &b, &out_alias) == MAT_ERR_ALIAS);
    /* Unlike mat_add, in-place is never safe, even with matching strides. */
    CHECK(mat_mult(&square, &out, &square) == MAT_ERR_ALIAS);
    CHECK(mat_mult(&out, &square, &square) == MAT_ERR_ALIAS);
    CHECK(equals(&out, untouched));
}

int main(void)
{
    test_non_square();
    test_identity();
    test_transposed_views();
    test_submatrix_views();
    test_errors();

    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures != 0;
}
