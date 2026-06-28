idf_component_register(
    SRCS "main.c"
         "uart_protocol.c"
         "onenet_http.c"
         "oled_display.c"
    INCLUDE_DIRS "."
    REQUIRES driver nvs_flash esp_wifi esp_event esp_netif
             esp_http_client cJSON
)
