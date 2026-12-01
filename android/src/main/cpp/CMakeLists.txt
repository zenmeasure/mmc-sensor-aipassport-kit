cmake_minimum_required(VERSION 3.22.1)
project(mmc_sensor_jni LANGUAGES C)

set(KIT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(MMC_INC_DIR "${KIT_ROOT}/components/mmc_sensor/include")
set(MMC_LIB_FILE "${KIT_ROOT}/lib/android/${ANDROID_ABI}/libmmc_sensor.a")

if(NOT EXISTS "${MMC_LIB_FILE}")
    message(FATAL_ERROR
        "Prebuilt libmmc_sensor.a not found for ANDROID_ABI='${ANDROID_ABI}' at '${MMC_LIB_FILE}'.")
endif()

add_library(mmc_sensor_core STATIC IMPORTED)
set_target_properties(mmc_sensor_core PROPERTIES IMPORTED_LOCATION "${MMC_LIB_FILE}")

add_library(mmc_sensor_jni SHARED mmc_sensor_jni.c)
target_include_directories(mmc_sensor_jni PRIVATE "${MMC_INC_DIR}")
target_compile_options(mmc_sensor_jni PRIVATE -std=c11 -Wall -Wextra -Werror -Os)
target_link_options(mmc_sensor_jni PRIVATE -Wl,-z,max-page-size=16384)
target_link_libraries(mmc_sensor_jni PRIVATE mmc_sensor_core)
