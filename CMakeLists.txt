# Проект 36 — альфа 0.0.35. Qt 6 + QML, Android 9+ (API 28), только вертикальная ориентация.
#
# Логика (ядро, конструктор, проверки режимов) — чистый C++17 в библиотеке p36_logic, без Qt.
# Приложение Qt/QML — src/app. Базы, lang и конфиг встраиваются в приложение как ресурсы Qt.
# Сборка и подпись APK/AAB делаются в проекте Qt автора; здесь только исходники.

cmake_minimum_required(VERSION 3.21)

project(Project36 VERSION 0.0.35 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(P36_BUILD_APP "Собирать приложение Qt/QML" ON)
option(P36_BUILD_TESTS "Собирать тесты логики (без Qt)" ON)

add_library(p36_logic STATIC
    src/core/model.h src/core/model.cpp
    src/core/log.h
    src/core/json_io.h src/core/json_io.cpp
    src/core/content.h src/core/content.cpp
    src/core/lang.h src/core/lang.cpp
    src/core/config.h src/core/config.cpp
    src/core/progress.h src/core/progress.cpp
    src/core/userdata.h src/core/userdata.cpp
    src/core/ext.h
    src/constructor/match.h src/constructor/match.cpp
    src/constructor/editor.h src/constructor/editor.cpp
    src/modes/learning/recognition.h src/modes/learning/recognition.cpp
    src/modes/strategies/guess.h src/modes/strategies/guess.cpp
)
target_include_directories(p36_logic PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
set_target_properties(p36_logic PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Заготовка LLM-проверки режимов 4–5 (0.0.35). ВЫКЛЮЧЕНА (config.llm_check.enabled = false)
# и в приложение НЕ подключена: p36_llm линкуется только с тестами. Сети нет (Q-08).
add_library(p36_llm STATIC
    src/modes/llm/llm_check.h src/modes/llm/llm_check.cpp
)
target_link_libraries(p36_llm PUBLIC p36_logic)

if(P36_BUILD_APP)
    include(src/app/app.cmake)
endif()

if(P36_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
