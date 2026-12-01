set(MMC_SENSOR_SRCS "")
set(MMC_SENSOR_PRIV_REQUIRES esp_timer freertos nvs_flash)

if(NOT IDF_TARGET STREQUAL "esp32s2")
    list(APPEND MMC_SENSOR_PRIV_REQUIRES bt)
endif()

if(CONFIG_BT_NIMBLE_ENABLED AND CONFIG_BT_NIMBLE_ROLE_OBSERVER)
    list(APPEND MMC_SENSOR_SRCS "src/mmc_scanner.c")
endif()

idf_component_register(
    SRCS ${MMC_SENSOR_SRCS}
    INCLUDE_DIRS "include"
    PRIV_REQUIRES ${MMC_SENSOR_PRIV_REQUIRES}
)

set(MMC_SENSOR_LIB "${CMAKE_CURRENT_LIST_DIR}/lib/${IDF_TARGET}/libmmc_sensor.a")
if(NOT EXISTS "${MMC_SENSOR_LIB}")
    message(FATAL_ERROR
        "Prebuilt libmmc_sensor.a not found for IDF_TARGET='${IDF_TARGET}' at '${MMC_SENSOR_LIB}'. "
        "Supported prebuilt targets are: esp32c2, esp32c3, esp32c6, esp32h2. "
        "Verify your IDF_TARGET or components/mmc_sensor/lib/ directory.")
endif()

add_prebuilt_library(mmc_sensor_core "${MMC_SENSOR_LIB}")
target_link_libraries(${COMPONENT_LIB} INTERFACE mmc_sensor_core)
if(CONFIG_BT_NIMBLE_ENABLED AND CONFIG_BT_NIMBLE_ROLE_OBSERVER)
    target_link_libraries(${COMPONENT_LIB} PRIVATE mmc_sensor_core)
endif()
