add_executable(test_mat_core test_mat_core.c)
target_link_libraries(test_mat_core PRIVATE matrix)
add_test(NAME mat_core COMMAND test_mat_core)

add_executable(test_mat_mult test_mat_mult.c)
target_link_libraries(test_mat_mult PRIVATE matrix)
add_test(NAME mat_mult COMMAND test_mat_mult)

add_executable(test_mat_trans test_mat_trans.c)
target_link_libraries(test_mat_trans PRIVATE matrix)
add_test(NAME mat_trans COMMAND test_mat_trans)

add_executable(test_mat_arith test_mat_arith.c)
target_link_libraries(test_mat_arith PRIVATE matrix)
add_test(NAME mat_arith COMMAND test_mat_arith)

add_executable(test_mat_alloc test_mat_alloc.c)
target_link_libraries(test_mat_alloc PRIVATE matrix)
add_test(NAME mat_alloc COMMAND test_mat_alloc)
