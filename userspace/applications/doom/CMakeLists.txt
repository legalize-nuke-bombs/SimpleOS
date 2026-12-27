simpleos_add_application(doom)
target_compile_definitions(doom PRIVATE NORMALUNIX LINUX)
target_include_directories(doom PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
