# Сборка под Android: пакет, иконка и манифест основного приложения, модель в assets, варианты расчёта ggml.
if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(WARNING "ИИ-наставник рассчитан на 64-битные телефоны (arm64-v8a). На ${ANDROID_ABI} он будет очень медленным.")
endif()
set(PKG "${CMAKE_CURRENT_BINARY_DIR}/android-package")
file(COPY "${P36_MAIN_DIR}/android/" DESTINATION "${PKG}")

# build.gradle — шаблон вашей версии Qt, добавлено одно: не сжимать .gguf, иначе модель нельзя читать из APK.
get_target_property(QT_CORE_LOCATION Qt6::Core LOCATION)
get_filename_component(QT_ROOT "${QT_CORE_LOCATION}/../.." ABSOLUTE)
file(READ "${QT_ROOT}/src/android/templates/build.gradle" GRADLE)
if(GRADLE MATCHES "noCompress[^\n]*'rcc'")
    string(REGEX REPLACE "(noCompress[^\n]*'rcc')" "\\1, 'gguf'" GRADLE "${GRADLE}")
else()
    string(APPEND GRADLE "\nandroid {\n    androidResources {\n        noCompress 'rcc', 'gguf'\n    }\n}\n")
endif()
file(WRITE "${PKG}/build.gradle" "${GRADLE}")

if(EXISTS "${P36AI_MODEL_FILE}")
    file(MAKE_DIRECTORY "${PKG}/assets/models")
    file(REMOVE "${PKG}/assets/models/mentor.gguf")
    file(CREATE_LINK "${P36AI_MODEL_FILE}" "${PKG}/assets/models/mentor.gguf" COPY_ON_ERROR)
endif()

target_link_libraries(appProject36AI PRIVATE android)
set_target_properties(appProject36AI PROPERTIES
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_PACKAGE_NAME "org.project36.ai" # отдельный пакет: ставится рядом с основным приложением
    QT_ANDROID_VERSION_CODE 20
    QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${PKG}")

# Библиотеки llama.cpp кладём в APK сами: варианты ggml-cpu открываются по имени во время работы.
if(TARGET ggml-cpu-android_armv8.0_1)
    set(LIB_DIR "${CMAKE_CURRENT_BINARY_DIR}/ai-libs")
    set(VARIANTS "")
    set(LIBS "")
    set(TARGETS llama ggml ggml-base)
    foreach(V armv8.0_1 armv8.2_1 armv8.2_2 armv8.6_1 armv9.0_1 armv9.2_1 armv9.2_2)
        if(TARGET ggml-cpu-android_${V})
            list(APPEND TARGETS ggml-cpu-android_${V})
            list(APPEND VARIANTS "\"libggml-cpu-android_${V}.so\"")
        endif()
    endforeach()
    foreach(T ${TARGETS})
        set_target_properties(${T} PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${LIB_DIR}" RUNTIME_OUTPUT_DIRECTORY "${LIB_DIR}")
        add_dependencies(appProject36AI ${T})
        list(APPEND LIBS "${LIB_DIR}/lib${T}.so")
    endforeach()
    list(JOIN VARIANTS "," VARIANTS)
    target_compile_definitions(p36_mentor PRIVATE "P36AI_CPU_VARIANTS=${VARIANTS}")
    set_property(TARGET appProject36AI PROPERTY QT_ANDROID_EXTRA_LIBS "${LIBS}")
endif()
