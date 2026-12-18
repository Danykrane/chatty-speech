add_executable(views_test conversation_widget_test.cc)
target_link_libraries(views_test ApplicationViews GTest::gmock Qt6::Test)
gtest_discover_tests(views_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
