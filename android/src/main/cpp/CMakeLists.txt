cmake_minimum_required(VERSION 3.22.1)
project(zm_sensor_jni LANGUAGES C)

set(KIT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(ZM_INC_DIR "${KIT_ROOT}/components/zm_sensor/include")
set(ZM_LIB_FILE "${KIT_ROOT}/lib/android/${ANDROID_ABI}/libzm_sensor.a")

if(NOT EXISTS "${ZM_LIB_FILE}")
    message(FATAL_ERROR
        "Prebuilt libzm_sensor.a not found for ANDROID_ABI='${ANDROID_ABI}' at '${ZM_LIB_FILE}'.")
endif()

add_library(zm_sensor_core STATIC IMPORTED)
set_target_properties(zm_sensor_core PROPERTIES IMPORTED_LOCATION "${ZM_LIB_FILE}")

add_library(zm_sensor_jni SHARED zm_sensor_jni.c)
target_include_directories(zm_sensor_jni PRIVATE "${ZM_INC_DIR}")
target_compile_options(zm_sensor_jni PRIVATE -std=c11 -Wall -Wextra -Werror -Os)
target_link_options(zm_sensor_jni PRIVATE -Wl,-z,max-page-size=16384)
target_link_libraries(zm_sensor_jni PRIVATE zm_sensor_core)
