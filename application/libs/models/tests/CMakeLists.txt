add_executable(models_test listening_test.cc)
target_link_libraries(models_test ApplicationModels GTest::gtest_main)
target_compile_definitions(models_test PRIVATE SAMPLES_DIRECTORY="${PROJECT_SOURCE_DIR}/samples")
gtest_discover_tests(models_test)
