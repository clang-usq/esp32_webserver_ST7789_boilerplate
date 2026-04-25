#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_spiffs.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"
#include "string.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_MOSI 22
#define PIN_SCLK 23
#define PIN_RST  1
#define PIN_DC   2
#define PIN_CS   21

#define LCD_HOST   SPI2_HOST
#define LCD_W      240
#define LCD_H      280
#define LCD_X_GAP  0
#define LCD_Y_GAP  20


//mounts files - configured within sdkconfig
#define HUMIDITY_PNG_PATH "A:/assets/humidity.png"
#define RAINFALL_PNG_PATH "A:/assets/rainfall.png"
#define WINDSPEED_PNG_PATH "A:/assets/wind_speed.png"
#define WINDDIRECTION_PNG_PATH "A:/assets/wind_direction.png"


//create a struct ot hold the data
typedef struct {
    lv_obj_t *main_screen;
    lv_obj_t *humidity_value_label;
    lv_obj_t *wind_speed_value_label;
    lv_obj_t *wind_direction_value_label;
    lv_obj_t *rainfall_value_label;
} weather_view_t ;

static weather_view_t weather_view;

//init the filesystem /spifs
static void init_fs(void)
{
    const esp_vfs_spiffs_conf_t conf = {
        .base_path = "/assets",
        .partition_label = "assets",
        .max_files = 5,
        .format_if_mount_failed = false,
    };

    ESP_ERROR_CHECK(esp_vfs_spiffs_register(&conf));
}


void weather_dash_init(weather_view_t *view)
{   
    view->main_screen = lv_screen_active();

    lv_obj_set_style_bg_color(view->main_screen, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(view->main_screen, LV_OPA_COVER, 0);


    //descripter arrays - shown in lvgl example Grid
    static int32_t col_dsc[] = {30, 100, 50, LV_GRID_TEMPLATE_LAST};
    static int32_t row_dsc[] = {50, 50, 50, 50, 70, LV_GRID_TEMPLATE_LAST};

    //create the grid
    lv_obj_t *flex_grid = lv_obj_create(view->main_screen);
    // setup column array 
    lv_obj_set_style_grid_column_dsc_array(flex_grid, col_dsc, 0);
    lv_obj_set_style_grid_row_dsc_array(flex_grid, row_dsc, 0);

    lv_obj_set_size(flex_grid, LCD_W, LCD_H);
    lv_obj_set_style_bg_color(flex_grid, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(flex_grid, LV_OPA_COVER, 0);

    //remove the feault  borders creating white line around the edge
    lv_obj_set_style_border_width(flex_grid, 0, 0);
    lv_obj_set_style_outline_width(flex_grid, 0, 0);
    lv_obj_set_style_shadow_width(flex_grid, 0, 0);

    lv_obj_center(flex_grid);
    lv_obj_set_layout(flex_grid, LV_LAYOUT_GRID);

    //column and row padding
    lv_obj_set_style_pad_all(flex_grid, 15, 0);
    // lv_obj_set_style_pad_column(flex_grid, 12, 0);
    // lv_obj_set_style_pad_row(flex_grid, 8, 0);


    //set cell values 
    //icon at 0, 0
    lv_obj_t *humidity_icon = lv_image_create(flex_grid);
    lv_image_set_src(humidity_icon,HUMIDITY_PNG_PATH);
    //scale to 50% 0-255
    // lv_image_set_scale(humidity_icon, 220);
    lv_obj_set_grid_cell(humidity_icon, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 0, 1);
    
    //cell 1, 0
    lv_obj_t *humidity_label = lv_label_create(flex_grid);

    lv_obj_set_grid_cell(humidity_label, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, 0, 1);
    lv_label_set_text(humidity_label, "Humidity");
    lv_obj_set_style_text_color(humidity_label, lv_color_hex(0x000000), 0);

    //cell 2, 0
    view->humidity_value_label = lv_label_create(flex_grid);


    lv_obj_set_grid_cell(view->humidity_value_label, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_CENTER, 0, 1);
    lv_label_set_text(view->humidity_value_label, "-- %%");
    lv_obj_set_style_text_color(view->humidity_value_label, lv_color_hex(0x000000), 0);

    //Wind Speed
    //icon at 0, 1
    lv_obj_t *wind_speed_icon = lv_image_create(flex_grid);
    lv_image_set_src(wind_speed_icon, WINDSPEED_PNG_PATH);
    //scale to 50% 0-255
    // lv_image_set_scale(humidity_icon, 220);
    lv_obj_set_grid_cell(wind_speed_icon, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 1, 1);


    //cell 1, 1
    lv_obj_t *wind_speed_label = lv_label_create(flex_grid);

    lv_obj_set_grid_cell(wind_speed_label, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    lv_label_set_text(wind_speed_label, "Wind Speed");
    lv_obj_set_style_text_color(wind_speed_label, lv_color_hex(0x000000), 0);

    //cell 2, 1
    weather_view.wind_speed_value_label = lv_label_create(flex_grid);


    lv_obj_set_grid_cell(weather_view.wind_speed_value_label, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    lv_label_set_text_fmt(weather_view.wind_speed_value_label, "-- m/s");
    lv_obj_set_style_text_color(weather_view.wind_speed_value_label, lv_color_hex(0x000000), 0);

    //Wind Direction
    //icon at 0, 1
    lv_obj_t *wind_direction_icon = lv_image_create(flex_grid);
    lv_image_set_src(wind_direction_icon, WINDDIRECTION_PNG_PATH);
    //scale to 50% 0-255
    // lv_image_set_scale(humidity_icon, 220);
    lv_obj_set_grid_cell(wind_direction_icon, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 2, 1);

    //cell 1, 2
    lv_obj_t *wind_direction_label = lv_label_create(flex_grid);

    lv_obj_set_grid_cell(wind_direction_label, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, 2, 1);
    lv_label_set_text(wind_direction_label, "Wind Dir");
    lv_obj_set_style_text_color(wind_direction_label, lv_color_hex(0x000000), 0);

    //cell 2, 2
    weather_view.wind_direction_value_label = lv_label_create(flex_grid);

    lv_obj_set_grid_cell(weather_view.wind_direction_value_label, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_CENTER, 2, 1);
    lv_label_set_text_fmt(weather_view.wind_direction_value_label, "-- deg");
    lv_obj_set_style_text_color(weather_view.wind_direction_value_label, lv_color_hex(0x000000), 0);

    //Rainfall
    lv_obj_t *rainfall_icon = lv_image_create(flex_grid);
    lv_image_set_src(rainfall_icon, RAINFALL_PNG_PATH);
    //scale to 50% 0-255
    // lv_image_set_scale(humidity_icon, 220);
    lv_obj_set_grid_cell(rainfall_icon, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 3, 1);

    //cell 1, 3
    lv_obj_t *rainfall_label = lv_label_create(flex_grid);

    lv_obj_set_grid_cell(rainfall_label, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, 3, 1);
    lv_label_set_text(rainfall_label, "Rainfall");
    lv_obj_set_style_text_color(rainfall_label, lv_color_hex(0x000000), 0);

    //cell 2, 3
    weather_view.rainfall_value_label = lv_label_create(flex_grid);

    lv_obj_set_grid_cell(weather_view.rainfall_value_label, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_CENTER, 3, 1);
    lv_label_set_text_fmt(weather_view.rainfall_value_label, "-- mm ");
    lv_obj_set_style_text_color(weather_view.rainfall_value_label, lv_color_hex(0x000000), 0);
}

void weather_dash_update_humidity(weather_view_t *view)
{
    int8_t humidity = 60;
    lv_label_set_text_fmt(view->humidity_value_label, "%d %%", humidity);
}

void weather_dash_update_rainfall(weather_view_t *view)
{
    //update via API later
    int8_t rainfall = 20;
    lv_label_set_text_fmt(view->rainfall_value_label, "%d mm", rainfall);
}

void weather_dash_update_wind_data(weather_view_t *view)
{
    //update via API later
    uint16_t wind_direction = 250;
    uint8_t wind_speed = 12;


    lv_label_set_text_fmt(view->wind_direction_value_label, "%d deg", wind_direction);
    //apparently floats are not as simple to maintain. Perhaps need to modulus and multiply by 100 or something to get the 2 decimal points
    lv_label_set_text_fmt(view->wind_speed_value_label, "%d m/s", wind_speed);
}
void weather_update(void *arg)
{
    weather_view_t *view = (weather_view_t *)arg;
    while(1) 
    {
        //read humidty and then pass to the update function
        lvgl_port_lock(0);
        weather_dash_update_humidity(view);
        weather_dash_update_rainfall(view);
        weather_dash_update_wind_data(view);
        lvgl_port_unlock();
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void app_main(void)
{
    init_fs();

    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_DC,
        .cs_gpio_num = PIN_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .spi_mode = 0,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io));

    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        //memory order is flipped - little endian fixed color bytes
        .data_endian = LCD_RGB_DATA_ENDIAN_LITTLE,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_config, &panel));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, LCD_X_GAP, LCD_Y_GAP));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

    //setup lvgl port
    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = LCD_W,
        .double_buffer = true,
        .hres = LCD_W,
        .vres = LCD_H,
        .monochrome = false,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = true,
        },
    };
    lv_display_t *display = lvgl_port_add_disp(&disp_cfg);

    (void)display;

    weather_dash_init(&weather_view);

    lvgl_port_unlock();

    //create the RTOS task
    xTaskCreate(weather_update, "weather_update", 4096, &weather_view, 5, NULL);
}
