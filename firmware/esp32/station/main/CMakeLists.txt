idf_component_register(SRCS "frostkern_main.c" "app_uart_protocol.c" "config_sync.c"
                    PRIV_REQUIRES esp_wifi esp_event esp_netif nvs_flash esp_timer
                                  esp_driver_uart esp_driver_usb_serial_jtag esp_http_client mbedtls
                    INCLUDE_DIRS ".")
