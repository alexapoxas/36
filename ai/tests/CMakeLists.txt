add_executable(p36ai_tests test_mentor.cpp)
target_link_libraries(p36ai_tests PRIVATE p36_mentor)
target_compile_definitions(p36ai_tests PRIVATE P36_MAIN_DIR="${P36_MAIN_DIR}" P36_AI_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME p36ai_tests COMMAND p36ai_tests)
