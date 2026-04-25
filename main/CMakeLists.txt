idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES driver esp_lcd esp_lvgl_port spiffs lvgl
)
#spiffs_create_partition_image(assets ../assets FLASH_IN_PROJECT)- Flashes the fs - below keeps it build but doesnt reflash
spiffs_create_partition_image(assets ../assets)
