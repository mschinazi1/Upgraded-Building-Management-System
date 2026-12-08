#include "header.h"

// Define the GPIO pin
#define I2C_MASTER_SDA_IO 21
#define I2C_MASTER_SCL_IO 22
#define I2C_MASTER_FREQ_HZ 100000

static i2c_bus_handle_t i2c_bus = NULL;
static bme280_handle_t bme280 = NULL;

// Tag for logging
static const char *TAG = "BME280";

void bme_task(void *pvParameters)
{

    // Step1: Init I2C bus
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    i2c_bus = i2c_bus_create(I2C_NUM_0, &conf);

    // Step2: Init bme280
    bme280 = bme280_create(i2c_bus, BME280_I2C_ADDRESS_DEFAULT);
    if (bme280_default_init(bme280) != ESP_OK)
    {
        ESP_LOGE(TAG, "BME280 INIT FAILED");
        return;
    }

    float temperature = 0.0f, humidity = 0.0f, pressure = 0.0f;

    while (1)
    {
        // This library uses a simple function to read float data
        if (bme280_read_temperature(bme280, &temperature) == ESP_OK &&
            bme280_read_humidity(bme280, &humidity) == ESP_OK &&
            bme280_read_pressure(bme280, &pressure) == ESP_OK)
        {

            ESP_LOGI(TAG, "Temperature: %.1f°C/%.1f°F, Humidity: %.2f%%, Pressure: %.2f hPa", temperature, (temperature * 1.8) + 32, humidity, pressure);
        }
        else
        {
            ESP_LOGW(TAG, "Failed to read data from sensor");
        }

        // Wait 2 seconds before the next reading
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init();

    // Create the sensor reading task
    xTaskCreate(bme_task, "bme_task", 2048, NULL, 5, NULL);
}
