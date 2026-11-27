#include "led_strip.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_adc/adc_oneshot.h"

#define RED 256
#define GREEN 512
#define BLUE 768

#define ADC_MAX_VALUE 4095

#define POT_ADC_CHANNEL ADC_CHANNEL_3
#define RGB_PIN 48
#define NUM_LEDS 1

typedef struct
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} RgbColor;


led_strip_handle_t led;

void initRgbLed()
{
    led_strip_config_t strip_config = {};

    strip_config.strip_gpio_num = RGB_PIN;
    strip_config.max_leds = NUM_LEDS;
    strip_config.led_model = LED_MODEL_WS2812;
    strip_config.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;

    led_strip_rmt_config_t rmt_config = {};

    rmt_config.clk_src = RMT_CLK_SRC_DEFAULT;
    rmt_config.resolution_hz = 10 * 1000 * 1000;
    rmt_config.mem_block_symbols = 64;
    rmt_config.flags.with_dma = false;

    ESP_ERROR_CHECK(
        led_strip_new_rmt_device(
            &strip_config,
            &rmt_config,
            &led
        )
    );
}

adc_oneshot_unit_handle_t adc_handle;

void init_adc()
{
    adc_oneshot_unit_init_cfg_t init_config = {};
    init_config.unit_id = ADC_UNIT_1;
    init_config.clk_src = ADC_RTC_CLK_SRC_DEFAULT;
    init_config.ulp_mode = ADC_ULP_MODE_DISABLE;

    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc_handle));

    adc_oneshot_chan_cfg_t channel_config = {};
    channel_config.atten = ADC_ATTEN_DB_12;
    channel_config.bitwidth = ADC_BITWIDTH_DEFAULT;

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            adc_handle,
            ADC_CHANNEL_3,
            &channel_config
        )
    );
}


QueueHandle_t colorQueue;

RgbColor calculateColor(int potentiometer_value)
{
    int colorGradation =
        (potentiometer_value * 767) / ADC_MAX_VALUE;

    RgbColor color = {};

    switch (colorGradation / 256)
    {
        case 0:
        {
            color.red = colorGradation;
            break;
        }

        case 1:
        {
            int value = colorGradation - RED;

            color.red = 255 - value;
            color.green = value;
            break;
        }

        case 2:
        {
            int value = colorGradation - GREEN;

            color.green = 255 - value;
            color.blue = value;
            break;
        }
    }

    return color;
}

void potentiometerTask(void *pvParameters)
{
    while (1)
    {
        int potentiometer_value = 0;

        ESP_ERROR_CHECK(
            adc_oneshot_read(
                adc_handle,
                POT_ADC_CHANNEL,
                &potentiometer_value
            )
        );

        RgbColor color = calculateColor(potentiometer_value);

        xQueueOverwrite(colorQueue, &color);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void rgbLedTask(void *pvParameters)
{
    RgbColor color = {};

    while (1)
    {
        if (xQueueReceive(
                colorQueue,
                &color,
                portMAX_DELAY
            ) == pdTRUE)
        {
            ESP_ERROR_CHECK(
                led_strip_set_pixel(
                    led,
                    0,
                    color.red,
                    color.green,
                    color.blue
                )
            );

            ESP_ERROR_CHECK(led_strip_refresh(led));
        }
    }
}


extern "C" void app_main(void)
{
    initRgbLed();
    init_adc();

    colorQueue = xQueueCreate(1, sizeof(RgbColor));

    if (colorQueue == NULL)
    {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }

    xTaskCreate(
        potentiometerTask,
        "potentiometerTask",
        4096,
        NULL,
        5,
        NULL
    );

    xTaskCreate(
        rgbLedTask,
        "rgbLedTask",
        4096,
        NULL,
        5,
        NULL
    );
}
