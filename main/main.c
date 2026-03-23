// #define DEFAULT
#define KUN
// #define LVGL

#if defined(DEFAULT)
 #include <stdio.h>
 #include <time.h>
 #include <sys/time.h>
 
 #include "freertos/FreeRTOS.h"
 #include "freertos/task.h"
 
 #include "unity.h"
 
 #include "esp_log.h"
 
 #include "ssd1306.h"
 #include "ssd1306_fonts.h"
 
 #define I2C_MASTER_SCL_IO 16      /*!< gpio number for I2C master clock */
 #define I2C_MASTER_SDA_IO 4      /*!< gpio number for I2C master data  */
 #define I2C_MASTER_NUM I2C_NUM_0  /*!< I2C port number for master dev */
 #define I2C_MASTER_FREQ_HZ 100000 /*!< I2C master clock frequency */
 
static const char *TAG = "ssd1306 test";
 
static ssd1306_handle_t dev = NULL;
static bool test_running;
 
time_t g_now;

/******** Test Function ****************/
esp_err_t ssd1306_show_time(ssd1306_handle_t dev)
{
     struct tm timeinfo;
     char strftime_buf[64];
     time(&g_now);
     g_now++;
     setenv("TZ", "GMT-8", 1);
     tzset();
     localtime_r(&g_now, &timeinfo);
     strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
 
     ssd1306_draw_3216char(dev, 0, 16, strftime_buf[11]);
     ssd1306_draw_3216char(dev, 16, 16, strftime_buf[12]);
     ssd1306_draw_3216char(dev, 32, 16, strftime_buf[13]);
     ssd1306_draw_3216char(dev, 48, 16, strftime_buf[14]);
     ssd1306_draw_3216char(dev, 64, 16, strftime_buf[15]);
     ssd1306_draw_1616char(dev, 80, 32, strftime_buf[16]);
     ssd1306_draw_1616char(dev, 96, 32, strftime_buf[17]);
     ssd1306_draw_1616char(dev, 112, 32, strftime_buf[18]);
 
     char *day = strftime_buf;
     day[3] = '\0';
     ssd1306_draw_string(dev, 87, 16, (const uint8_t *)day, 14, 1);
     ssd1306_draw_string(dev, 0, 52, (const uint8_t *)"IKUN", 12, 1);
     ssd1306_draw_string(dev, 52, 52, (const uint8_t *)">_<", 12, 1);
     ssd1306_draw_string(dev, 98, 52, (const uint8_t *)"ikun", 12, 1);
 
     return ssd1306_refresh_gram(dev);
}
 
esp_err_t ssd1306_show_signs(ssd1306_handle_t dev)
{
     ssd1306_clear_screen(dev, 0x00);
 
     ssd1306_draw_bitmap(dev, 0, 2, &c_chSingal816[0], 16, 8);
     ssd1306_draw_bitmap(dev, 24, 2, &c_chBluetooth88[0], 8, 8);
     ssd1306_draw_bitmap(dev, 40, 2, &c_chMsg816[0], 16, 8);
     ssd1306_draw_bitmap(dev, 64, 2, &c_chGPRS88[0], 8, 8);
     ssd1306_draw_bitmap(dev, 90, 2, &c_chAlarm88[0], 8, 8);
     ssd1306_draw_bitmap(dev, 112, 2, &c_chBat816[0], 16, 8);
 
     return ssd1306_refresh_gram(dev);
}
 /**
  * @brief i2c master initialization
  */
static void i2c_bus_init(void)
{
     i2c_config_t conf;
     conf.mode = I2C_MODE_MASTER;
     conf.sda_io_num = (gpio_num_t)I2C_MASTER_SDA_IO;
     conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
     conf.scl_io_num = (gpio_num_t)I2C_MASTER_SCL_IO;
     conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
     conf.master.clk_speed = I2C_MASTER_FREQ_HZ;
     conf.clk_flags = I2C_SCLK_SRC_FLAG_FOR_NOMAL;
 
     esp_err_t ret = i2c_param_config(I2C_MASTER_NUM, &conf);
     TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "I2C config returned error");
 
     ret = i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
     TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "I2C install returned error");
}
 
static void dev_ssd1306_initialization(void)
{
     esp_err_t ret;
 
     ESP_LOGI(TAG, "OLED initialization");
     i2c_bus_init();
     dev = ssd1306_create(I2C_MASTER_NUM, SSD1306_I2C_ADDRESS);
     TEST_ASSERT_NOT_NULL_MESSAGE(dev, "SSD1306 create returned error");
    
     // 刷新屏幕
     ret = ssd1306_refresh_gram(dev);
     TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "SSD1306 refresh gram returned error");
 
     // ret = ssd1306_show_signs(dev);
     // TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "SSD1306 show signs returned error");
}

static void ssd1306_test_task(void *pvParameters)
{
     esp_err_t ret;
     
     ESP_LOGI(TAG, "OLED task start");
     dev_ssd1306_initialization();

     while (test_running) {
        ret = ssd1306_show_time(dev);
        TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "SSD1306 show time returned error");
 
        vTaskDelay(100 / portTICK_PERIOD_MS);
     }
     ESP_LOGI(TAG, "OLED cleaning-up...");
 
     ssd1306_clear_screen(dev, 0);
 
     ret = ssd1306_refresh_gram(dev);
     TEST_ASSERT_EQUAL_MESSAGE(ESP_OK, ret, "SSD1306 refresh gram returned error");
 
     ssd1306_delete(dev);
     ret = i2c_driver_delete(I2C_MASTER_NUM);
     TEST_ASSERT_EQUAL(ESP_OK, ret);
 
     vTaskDelete(NULL);
}

void app_main(void)
{
    while (1) {
        test_running = true;
        xTaskCreate(&ssd1306_test_task, "ssd1306_test_task", 2048 * 2, NULL, 5, NULL);
        vTaskDelay(60000 / portTICK_PERIOD_MS); // run the test for 10 seconds
        test_running = false;                 // stop the test
        vTaskDelay(1000 / portTICK_PERIOD_MS);  // give the kernel some time to clean-up
    }
}

#elif defined(KUN)

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "breatheLight.h"
#include "displayKun.h"

void app_main(void)
{

    xTaskCreate(
        breathe_task,      // 任务函数
        "Breathe Task",    // 任务名称
        2048,              // 栈大小（字节）
        NULL,              // 任务参数
        2,                 // 任务优先级
        NULL               // 任务句柄
    );

    xTaskCreate(
        kunShowtimeTask,      
        "kunShowtime Task",    
        2048,              
        NULL,              
        3,                 
        NULL               
    );
}

#elif defined(LVGL)

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"

#define CONFIG_EXAMPLE_LCD_CONTROLLER_SSD1306 1

#if CONFIG_EXAMPLE_LCD_CONTROLLER_SH1107
#include "esp_lcd_sh1107.h"
#else
#include "esp_lcd_panel_vendor.h"
#endif

static const char *TAG = "example";

#define I2C_HOST  0

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXAMPLE_LCD_PIXEL_CLOCK_HZ    (400 * 1000)
#define EXAMPLE_PIN_NUM_SDA           15
#define EXAMPLE_PIN_NUM_SCL           5
#define EXAMPLE_PIN_NUM_RST           -1
#define EXAMPLE_I2C_HW_ADDR           0x3C

// The pixel number in horizontal and vertical
#if CONFIG_EXAMPLE_LCD_CONTROLLER_SSD1306
#define EXAMPLE_LCD_H_RES              128
#define EXAMPLE_LCD_V_RES              64
#elif CONFIG_EXAMPLE_LCD_CONTROLLER_SH1107
#define EXAMPLE_LCD_H_RES              64
#define EXAMPLE_LCD_V_RES              128
#endif

// Bit number used to represent command and parameter
#define EXAMPLE_LCD_CMD_BITS           8
#define EXAMPLE_LCD_PARAM_BITS         8

void example_lvgl_demo_ui(lv_disp_t *disp)
{
    lv_obj_t *scr = lv_disp_get_scr_act(disp);
    lv_obj_t *label = lv_label_create(scr);
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR); /* Circular scroll */
    lv_label_set_text(label, "Hello Espressif, Hello LVGL.");
    /* Size of the screen (if you use rotation 90 or 270, please set disp->driver->ver_res) */
#if LVGL_VERSION_MAJOR >= 9
    lv_obj_set_width(label, lv_display_get_physical_horizontal_resolution(disp));
#else
    lv_obj_set_width(label, disp->driver->hor_res);
#endif
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *kunlabel = lv_label_create(scr);
    lv_label_set_long_mode(kunlabel, LV_LABEL_LONG_SCROLL_CIRCULAR); /* Circular scroll */
    lv_label_set_text(kunlabel, "ikun ikun ikun ikun");
    lv_obj_set_width(kunlabel, lv_display_get_physical_horizontal_resolution(disp));
    // lv_obj_set_size(kunlabel, LV_SIZE_CONTENT, 20);
    lv_obj_align_to(kunlabel, label, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);

    lv_obj_t *txtlabel = lv_label_create(scr);
    lv_label_set_long_mode(txtlabel, LV_LABEL_LONG_SCROLL_CIRCULAR); /* Circular scroll */
    lv_label_set_text(txtlabel, ">_< >_< >_< >_< >_< >_< >_< >_< >_< >_< >_<");
    lv_obj_set_width(txtlabel, lv_display_get_physical_horizontal_resolution(disp));
    lv_obj_align_to(txtlabel, kunlabel, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);

    lv_obj_t *lastlabel = lv_label_create(scr);
    lv_label_set_long_mode(lastlabel, LV_LABEL_LONG_SCROLL_CIRCULAR); /* Circular scroll */
    lv_label_set_text(lastlabel, LV_SYMBOL_WIFI "Orz Orz Orz Orz Orz Orz Orz");
    lv_obj_set_width(lastlabel, lv_display_get_physical_horizontal_resolution(disp));
    lv_obj_align_to(lastlabel, txtlabel, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
}

void example_lvgl_ui_image(lv_disp_t *disp) {
    lv_obj_t *scr = lv_disp_get_scr_act(disp);
    /// image
    LV_IMG_DECLARE(frame_0173);
    lv_obj_t *image = lv_image_create(scr);
    lv_image_set_src(image, &frame_0173);
    lv_obj_align(image, LV_ALIGN_CENTER, 0, 0);
}

void app_main(void)
{
    // Initialize I2C bus ssd1306
    ESP_LOGI(TAG, "Initialize I2C bus");
    i2c_master_bus_handle_t i2c_bus = NULL;
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .i2c_port = I2C_HOST,
        .sda_io_num = EXAMPLE_PIN_NUM_SDA,
        .scl_io_num = EXAMPLE_PIN_NUM_SCL,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus));

    ESP_LOGI(TAG, "Install panel IO");
    esp_lcd_panel_io_handle_t io_handle_ssd1306 = NULL;
    esp_lcd_panel_io_i2c_config_t io_config_ssd1306 = {
        .dev_addr = EXAMPLE_I2C_HW_ADDR,
        .scl_speed_hz = EXAMPLE_LCD_PIXEL_CLOCK_HZ,
        .control_phase_bytes = 1,               // According to SSD1306 datasheet
        .lcd_cmd_bits = EXAMPLE_LCD_CMD_BITS,   // According to SSD1306 datasheet
        .lcd_param_bits = EXAMPLE_LCD_PARAM_BITS, // According to SSD1306 datasheet
#if CONFIG_EXAMPLE_LCD_CONTROLLER_SSD1306
        .dc_bit_offset = 6,                     // According to SSD1306 datasheet
#elif CONFIG_EXAMPLE_LCD_CONTROLLER_SH1107
        .dc_bit_offset = 0,                     // According to SH1107 datasheet
        .flags =
        {
            .disable_control_phase = 1,
        }
#endif
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(i2c_bus, &io_config_ssd1306, &io_handle_ssd1306));

    esp_lcd_panel_handle_t panel_handle_ssd1306 = NULL;
    esp_lcd_panel_dev_config_t panel_config_ssd1306 = {
        .bits_per_pixel = 1,
        .reset_gpio_num = EXAMPLE_PIN_NUM_RST,
#if (ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5,0,0))
        .color_space = ESP_LCD_COLOR_SPACE_MONOCHROME,
#endif
    };
#if CONFIG_EXAMPLE_LCD_CONTROLLER_SSD1306
#if (ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5,3,0))
    esp_lcd_panel_ssd1306_config_t ssd1306_config = {
        .height = EXAMPLE_LCD_V_RES,
    };
    panel_config_ssd1306.vendor_config = &ssd1306_config;
#endif
    ESP_LOGI(TAG, "Install SSD1306 panel driver");
    ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io_handle_ssd1306, &panel_config_ssd1306, &panel_handle_ssd1306));
#elif CONFIG_EXAMPLE_LCD_CONTROLLER_SH1107
    ESP_LOGI(TAG, "Install SH1107 panel driver");
    ESP_ERROR_CHECK(esp_lcd_new_panel_sh1107(io_handle, &panel_config, &panel_handle));
#endif

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle_ssd1306));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle_ssd1306));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle_ssd1306, true));

#if CONFIG_EXAMPLE_LCD_CONTROLLER_SH1107
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));
#endif

    // init lvgl ssd1306
    ESP_LOGI(TAG, "Initialize LVGL");
    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl_port_init(&lvgl_cfg);

    const lvgl_port_display_cfg_t disp_cfg_ssd1306 = {
        .io_handle = io_handle_ssd1306,
        .panel_handle = panel_handle_ssd1306,
        .buffer_size = EXAMPLE_LCD_H_RES * EXAMPLE_LCD_V_RES,
        .double_buffer = true,
        .hres = EXAMPLE_LCD_H_RES,
        .vres = EXAMPLE_LCD_V_RES,
        .monochrome = true,
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565,
#endif
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
#if LVGL_VERSION_MAJOR >= 9
            .swap_bytes = false,
#endif
            .sw_rotate = false,
        }
    };
    lv_disp_t *disp_ssd1306 = lvgl_port_add_disp(&disp_cfg_ssd1306);

    ESP_LOGI(TAG, "Display LVGL Scroll Text");
    // Lock the mutex due to the LVGL APIs are not thread-safe
    if (lvgl_port_lock(0)) {
        /* Rotation of the screen */
        lv_disp_set_rotation(disp_ssd1306, LV_DISPLAY_ROTATION_180);

        example_lvgl_demo_ui(disp_ssd1306);

        // Release the mutex
        lvgl_port_unlock();
    }
}
#endif
