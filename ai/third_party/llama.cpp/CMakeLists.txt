# llama.cpp (MIT, см. LICENSE) из пакета llama-cpp-python 0.3.38: только ядро, ggml и расчёт на процессоре.
# Без сервера, примеров, видеокарт и сети. Корневой CMakeLists.txt оригинала не используется.
set(LLAMA_VERSION_MAJOR 1)
set(LLAMA_VERSION_BASE "1.0.0")
set(LLAMA_VERSION "1.0.0-p36")
include(cmake/common.cmake)
add_subdirectory(ggml)
add_subdirectory(src)
