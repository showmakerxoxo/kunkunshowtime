#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void breathe_task(void *pvParameters)
{
    // 配置LEDC定时器
    ledc_timer_config_t timer_config = {
        .speed_mode = LEDC_HIGH_SPEED_MODE, // 高速模式
        .duty_resolution = LEDC_TIMER_10_BIT, // 分辨率设置为10位
        .freq_hz = 5000, // PWM信号频率为5kHz
        .timer_num = LEDC_TIMER_0, // 使用定时器0
        .clk_cfg = LEDC_AUTO_CLK // 时钟源自动配置
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_config));

    // 配置LEDC通道
    ledc_channel_config_t channel_config = {
        .speed_mode = LEDC_HIGH_SPEED_MODE, // 高速模式
        .channel = LEDC_CHANNEL_0, // 使用通道0
        .duty = 0, // 初始占空比为0
        .gpio_num = 2, // GPIO引脚号为2
        .hpoint = 0, // 高电平比较器值为0
        .timer_sel = LEDC_TIMER_0 // 选择定时器0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel_config));

    // 安装LEDC渐变功能
    ESP_ERROR_CHECK(ledc_fade_func_install(0));

    for(;;)
    {
        // 从0到最大占空比渐变，LED灯逐渐变亮
        // 设置占空比为最大值（1023） 参数 target_duty 的取值范围是 [0, (2**duty_resolution) - 1]
        // 这里的duty_resolution是10位，所以最大值是1023,2^10 - 1 = 1023
        ESP_ERROR_CHECK(ledc_set_fade_with_time(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, 1023, 2000));
        ESP_ERROR_CHECK(ledc_fade_start(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, LEDC_FADE_NO_WAIT));
        vTaskDelay(1000 / portTICK_PERIOD_MS);

        ESP_ERROR_CHECK(ledc_set_fade_with_time(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, 0, 2000));
        ESP_ERROR_CHECK(ledc_fade_start(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, LEDC_FADE_NO_WAIT));
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}
