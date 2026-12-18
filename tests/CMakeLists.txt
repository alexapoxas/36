add_executable(p36_tests
    main.cpp
    test_core.cpp
    test_constructor.cpp
    test_modes.cpp
    test_llm.cpp)
target_link_libraries(p36_tests PRIVATE p36_logic p36_llm)
target_compile_definitions(p36_tests PRIVATE P36_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME p36_tests COMMAND p36_tests)
