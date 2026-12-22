# Проект 36 с локальным ИИ-наставником, версия 0.2.0. Отдельный проект Qt: открывать этот файл.
#
# Исходники, базы и тексты основного приложения берутся из папки выше (P36_MAIN_DIR) и не меняются.
# Здесь добавлено: llama.cpp, модель внутри приложения, наставник для режимов 4–6, экран режима 6.
# Интернет приложению не нужен.
cmake_minimum_required(VERSION 3.21)
project(Project36AI VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(P36_MAIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." CACHE PATH "Папка основного приложения")
get_filename_component(P36_MAIN_DIR "${P36_MAIN_DIR}" ABSOLUTE)
if(NOT EXISTS "${P36_MAIN_DIR}/src/app/appcontroller.cpp")
    message(FATAL_ERROR "Не найдено основное приложение в ${P36_MAIN_DIR}. Папка ai должна лежать в корне проекта 36 (версия 0.1.11).")
endif()

option(P36AI_BUILD_APP "Собирать приложение Qt/QML" ON)
option(P36AI_BUILD_TESTS "Собирать тесты и tools/mentor_eval" ON)
option(P36AI_DOWNLOAD_MODEL "Скачать модель при настройке проекта, если её нет" ON)

# ---- Логика основного приложения (библиотеки p36_logic и p36_llm) ----
set(P36_BUILD_APP OFF CACHE BOOL "" FORCE)
set(P36_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${P36_MAIN_DIR}" main EXCLUDE_FROM_ALL)

# ---- llama.cpp ----
set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
set(GGML_LLAMAFILE OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LLAMA_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a")
    # Несколько вариантов расчёта: на старых процессорах работает базовый, на новых — быстрый.
    set(BUILD_SHARED_LIBS ON)
    set(GGML_BACKEND_DL ON CACHE BOOL "" FORCE)
    set(GGML_CPU_ALL_VARIANTS ON CACHE BOOL "" FORCE)
else()
    set(BUILD_SHARED_LIBS OFF)
    if(NOT ANDROID)
        set(GGML_NATIVE ON CACHE BOOL "" FORCE)
    endif()
endif()
# Движок без оптимизации в десятки раз медленнее, поэтому он оптимизирован и в сборке Debug.
set(P36AI_SAVED_C "${CMAKE_C_FLAGS_DEBUG}")
set(P36AI_SAVED_CXX "${CMAKE_CXX_FLAGS_DEBUG}")
if(NOT MSVC)
    set(CMAKE_C_FLAGS_DEBUG "-O3 -DNDEBUG")
    set(CMAKE_CXX_FLAGS_DEBUG "-O3 -DNDEBUG")
endif()
add_subdirectory(third_party/llama.cpp EXCLUDE_FROM_ALL)
set(CMAKE_C_FLAGS_DEBUG "${P36AI_SAVED_C}")
set(CMAKE_CXX_FLAGS_DEBUG "${P36AI_SAVED_CXX}")
unset(BUILD_SHARED_LIBS)

add_library(p36_mentor STATIC src/llama_engine.h src/llama_engine.cpp src/mentor.h src/mentor.cpp)
target_include_directories(p36_mentor PUBLIC src)
target_link_libraries(p36_mentor PUBLIC p36_logic p36_llm llama)
set_target_properties(p36_mentor PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(P36AI_BUILD_TESTS AND NOT ANDROID)
    enable_testing()
    add_subdirectory(tests)
    add_executable(mentor_eval tools/mentor_eval.cpp)
    target_link_libraries(mentor_eval PRIVATE p36_mentor)
    target_compile_definitions(mentor_eval PRIVATE P36_MAIN_DIR="${P36_MAIN_DIR}" P36_AI_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
endif()

if(P36AI_BUILD_APP)
    include(app.cmake)
endif()
