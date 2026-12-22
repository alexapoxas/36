# Приложение Qt: экраны и мост основного приложения + файлы этой папки. Подключается из CMakeLists.txt.
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Svg)
if(COMMAND qt_standard_project_setup)
    qt_standard_project_setup()
endif()

set(A "${CMAKE_CURRENT_SOURCE_DIR}")
set(GEN "${CMAKE_CURRENT_BINARY_DIR}/content")

# ---- Тексты и конфиг: основное приложение + наложение этой папки ----
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${P36_MAIN_DIR}/lang/ru_ru.json" "${P36_MAIN_DIR}/config/game_config.json"
    "${A}/lang/ai_ru_ru.json" "${A}/config/ai_config.json")
# Словарь плоский, при повторе ключа действует последний: дописываем ключи этой папки в конец.
file(READ "${P36_MAIN_DIR}/lang/ru_ru.json" MAIN_LANG)
file(READ "${A}/lang/ai_ru_ru.json" AI_LANG)
string(REGEX REPLACE "}[ \t\r\n]*$" "" MAIN_LANG "${MAIN_LANG}")
string(REGEX REPLACE "^[ \t\r\n]*{" "" AI_LANG "${AI_LANG}")
file(WRITE "${GEN}/lang/ru_ru.json.new" "${MAIN_LANG},${AI_LANG}")
file(READ "${P36_MAIN_DIR}/config/game_config.json" GAME_CONFIG)
file(READ "${A}/config/ai_config.json" AI_CONFIG)
foreach(PATH "scoring;mode4_weights" "scoring;mode5_weights" "llm_check;provider" "llm_check;max_user_field_chars"
             "llm_check;recommended_user_field_chars" "llm_check;providers")
    string(JSON VALUE GET "${AI_CONFIG}" game_config ${PATH})
    string(JSON TYPE TYPE "${AI_CONFIG}" game_config ${PATH})
    if(TYPE STREQUAL "STRING")
        set(VALUE "\"${VALUE}\"")
    endif()
    string(JSON GAME_CONFIG SET "${GAME_CONFIG}" ${PATH} "${VALUE}")
endforeach()
file(WRITE "${GEN}/config/game_config.json.new" "${GAME_CONFIG}")
foreach(F lang/ru_ru.json config/game_config.json)
    file(COPY_FILE "${GEN}/${F}.new" "${GEN}/${F}" ONLY_IF_DIFFERENT)
endforeach()

# ---- Модель ----
include(model.cmake)

# ---- Программа ----
qt_add_executable(appProject36AI
    src/main.cpp
    src/localai.h src/localai.cpp
    src/modelfile.h src/modelfile.cpp
    src/llmclient.cpp # вместо ../src/app/llmclient.cpp: запрос уходит локальной модели, а не в сеть
    "${P36_MAIN_DIR}/src/app/llmclient.h"
    "${P36_MAIN_DIR}/src/app/appcontroller.h" "${P36_MAIN_DIR}/src/app/appcontroller.cpp"
    "${P36_MAIN_DIR}/src/app/constructormodel.h" "${P36_MAIN_DIR}/src/app/constructormodel.cpp")
target_include_directories(appProject36AI PRIVATE src "${P36_MAIN_DIR}/src/app")

# Экраны основного приложения; одноимённые файлы из ai/qml их заменяют.
file(GLOB_RECURSE MAIN_QML CONFIGURE_DEPENDS RELATIVE "${P36_MAIN_DIR}" "${P36_MAIN_DIR}/src/*.qml")
list(REMOVE_ITEM MAIN_QML src/shell/qml/PracticeScreen.qml) # не используется с 0.0.38
file(GLOB AI_QML CONFIGURE_DEPENDS "${A}/qml/*.qml")
set(QML "")
foreach(F ${MAIN_QML})
    get_filename_component(NAME "${F}" NAME)
    set(FILE "${P36_MAIN_DIR}/${F}")
    if(EXISTS "${A}/qml/${NAME}")
        set(FILE "${A}/qml/${NAME}")
        list(REMOVE_ITEM AI_QML "${FILE}")
    endif()
    set_source_files_properties("${FILE}" PROPERTIES QT_RESOURCE_ALIAS "${F}")
    list(APPEND QML "${FILE}")
endforeach()
foreach(FILE ${AI_QML})
    get_filename_component(NAME "${FILE}" NAME)
    set_source_files_properties("${FILE}" PROPERTIES QT_RESOURCE_ALIAS "src/ai/qml/${NAME}")
    list(APPEND QML "${FILE}")
endforeach()
set_source_files_properties("${P36_MAIN_DIR}/src/shell/qml/Theme.qml" PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(appProject36AI URI P36 RESOURCE_PREFIX /qt/qml VERSION 1.0 QML_FILES ${QML})

file(GLOB MAIN_DATA CONFIGURE_DEPENDS
    "${P36_MAIN_DIR}/data/*.json" "${P36_MAIN_DIR}/data/images/*/*.svg" "${P36_MAIN_DIR}/data/images/*/*.png"
    "${P36_MAIN_DIR}/data/images/*/*.webp" "${P36_MAIN_DIR}/assets/brand/*.png" "${P36_MAIN_DIR}/assets/ui/*.png"
    "${P36_MAIN_DIR}/assets/fonts/*.ttf")
qt_add_resources(appProject36AI p36_content PREFIX "/" BASE "${P36_MAIN_DIR}" FILES ${MAIN_DATA})
qt_add_resources(appProject36AI p36_generated PREFIX "/" BASE "${GEN}"
    FILES "${GEN}/lang/ru_ru.json" "${GEN}/config/game_config.json")
qt_add_resources(appProject36AI p36_ai PREFIX "/" BASE "${A}"
    FILES config/ai_config.json prompts/local_mentor.json prompts/mode4_feedback.json prompts/mode5_check.json)

target_link_libraries(appProject36AI PRIVATE
    p36_mentor Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg)
target_compile_definitions(appProject36AI PRIVATE
    P36_VERSION="${PROJECT_VERSION}" P36AI_DEV_MODEL_DIR="${A}/models")
set_target_properties(appProject36AI PROPERTIES OUTPUT_NAME "Project36AI" WIN32_EXECUTABLE TRUE MACOSX_BUNDLE TRUE)

if(ANDROID)
    include(android.cmake)
elseif(P36AI_BUILD_TESTS)
    add_test(NAME p36ai_qml_smoke COMMAND appProject36AI WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
    set_tests_properties(p36ai_qml_smoke PROPERTIES
        ENVIRONMENT "P36_SMOKE_TEST=1;QT_QPA_PLATFORM=offscreen;XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/tests/config;XDG_DATA_HOME=${CMAKE_BINARY_DIR}/tests/data")
endif()
