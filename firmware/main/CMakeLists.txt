set(sources main.cpp board.cpp control_log.cpp esp_now_transport.cpp)
if(CONFIG_OPENSHD_SIMULATOR)
    list(APPEND sources simulator.cpp sim_haptic.cpp sim_imu.cpp)
endif()
idf_component_register(
    SRCS ${sources}
    PRIV_REQUIRES openshd_core esp_driver_gpio esp_driver_rmt esp_driver_spi
                  esp_driver_uart esp_driver_i2c esp_timer esp_wifi esp_netif esp_event esp_psram nvs_flash fatfs sdmmc
)
