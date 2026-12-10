idf_component_register(SRCS "main.c" "my_platform.c" "input.c" "ibus.c"
                    INCLUDE_DIRS "."
                    REQUIRES "bluepad32" "btstack" "esp_driver_uart" "esp_driver_gpio")
