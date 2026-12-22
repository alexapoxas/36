# Приложение Qt 6 + QML. Подключается из корневого CMakeLists.txt через include(),
# поэтому пути ниже — от корня репозитория.
#
# Перенос в свой проект Qt: скопировать src/, third_party/, data/, lang/, config/, assets/, android/
# и этот файл, затем include(src/app/app.cmake) после add_library(p36_logic ...).

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Svg Network)

if(COMMAND qt_standard_project_setup)
    qt_standard_project_setup()
endif()

qt_add_executable(appProject36
    src/app/main.cpp
    src/app/appcontroller.h src/app/appcontroller.cpp
    src/app/constructormodel.h src/app/constructormodel.cpp
    src/app/llmclient.h src/app/llmclient.cpp
    src/app/localai.h src/app/localai.cpp
    src/app/modelfile.h src/app/modelfile.cpp
)

set(P36_QML_FILES
    src/shell/qml/Main.qml
    src/shell/qml/Theme.qml
    src/shell/qml/StartScreen.qml
    src/shell/qml/MainMenu.qml
    src/shell/qml/InfoScreen.qml
    src/shell/qml/SettingsScreen.qml
    src/shell/qml/LearningScreen.qml
    src/shell/qml/GameScreen.qml
    src/shell/qml/InDevelopmentScreen.qml
    src/shell/qml/ScreenPage.qml
    src/shell/qml/PaperButton.qml
    src/shell/qml/PictureBox.qml
    src/shell/qml/Toast.qml
    src/shell/qml/TextBlock.qml
    src/shell/qml/ConfirmDialog.qml
    src/shell/qml/AiHintDialog.qml
    src/shell/qml/TabStrip.qml
    src/shell/qml/PaperBackground.qml
    src/shell/qml/PageHeader.qml
    src/shell/qml/LineIcon.qml
    src/shell/qml/SealNumber.qml
    src/shell/qml/SectionLabel.qml
    src/shell/qml/MenuCard.qml
    src/shell/qml/StratagemTile.qml
    src/shell/qml/Card.qml
    src/shell/qml/ThemeSwitch.qml
    src/modes/learning/qml/StudyView.qml
    src/modes/learning/qml/StratagemCardPage.qml
    src/modes/learning/qml/RecognitionView.qml
    src/modes/strategies/qml/StrategiesView.qml
    src/modes/strategies/qml/ExploreView.qml
    src/modes/strategies/qml/TasksView.qml
    src/modes/strategies/qml/StrategyCardPage.qml
    src/modes/strategies/qml/GuessPage.qml
    src/modes/strategies/qml/ConstructorPage.qml
    src/modes/strategies/qml/SaveConstructionDialog.qml
    src/constructor/qml/ConstructorView.qml
    src/constructor/qml/ElementPicker.qml
    src/constructor/qml/ElementChip.qml
    src/modes/llm/qml/PracticeTaskPage.qml
    src/modes/llm/qml/AnalystPage.qml
    src/modes/llm/qml/LimitedTextArea.qml
    src/modes/llm/qml/MentorFeedback.qml
    src/modes/llm/qml/BotFeedback.qml
    src/modes/llm/qml/CloudFeedback.qml
    src/modes/llm/qml/FreeGamePage.qml
)
set_source_files_properties(src/shell/qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appProject36
    URI P36
    RESOURCE_PREFIX /qt/qml
    VERSION 1.0
    QML_FILES ${P36_QML_FILES}
)

# Базы, языковые файлы, конфиг и картинки — ресурсы приложения (:/data/..., :/lang/..., :/config/...).
file(GLOB P36_DATA_FILES CONFIGURE_DEPENDS
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    data/*.json
    data/images/*/*.svg data/images/*/*.png data/images/*/*.webp
    lang/*.json
    config/*.json
    prompts/*.json
    assets/brand/*.png
    assets/ui/*.png
    assets/fonts/*.ttf)
qt_add_resources(appProject36 "p36_content" PREFIX "/" FILES ${P36_DATA_FILES})

target_link_libraries(appProject36 PRIVATE
    p36_logic p36_llm p36_mentor Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg Qt6::Network)
target_compile_definitions(appProject36 PRIVATE P36_VERSION="${PROJECT_VERSION}"
    P36AI_DEV_MODEL_DIR="${CMAKE_CURRENT_SOURCE_DIR}/ai/models")

set_target_properties(appProject36 PROPERTIES
    OUTPUT_NAME "Project36"
    QT_ANDROID_MIN_SDK_VERSION 28                      # Android 9
    QT_ANDROID_PACKAGE_NAME "org.project36.app"
    QT_ANDROID_VERSION_CODE 10
    QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE)
if(ANDROID)
    include(${CMAKE_CURRENT_SOURCE_DIR}/ai/android.cmake) # модель и библиотеки бота в APK
endif()

# Проверка сборки: интерфейс загружается из ресурсов без ошибок QML (неизвестные типы и т. п.).
# Запуск из отдельной папки, чтобы QML не находился на диске рядом с программой, как на Android.
if(P36_BUILD_TESTS AND NOT ANDROID)
    add_test(NAME p36_qml_smoke COMMAND $<TARGET_FILE:appProject36> WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
    set_tests_properties(p36_qml_smoke PROPERTIES ENVIRONMENT "P36_SMOKE_TEST=1;QT_QPA_PLATFORM=offscreen")
endif()
