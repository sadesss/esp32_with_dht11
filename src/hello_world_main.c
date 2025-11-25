#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "rom/ets_sys.h"

#define DHT_GPIO 4   // ⚠️ безопасный пин для DHT11

// Ожидание нужного уровня сигнала
static int wait_for_level(int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(DHT_GPIO) != level) {
        if ((esp_timer_get_time() - start) > timeout_us) {
            return -1;
        }
    }
    return 0;
}

// Чтение DHT11
static int read_dht11(uint8_t *temperature, uint8_t *humidity)
{
    uint8_t data[5] = {0};

    // Стартовый сигнал
    gpio_set_direction(DHT_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(DHT_GPIO, 0);
    vTaskDelay(pdMS_TO_TICKS(20));  // >18ms

    gpio_set_level(DHT_GPIO, 1);
    gpio_set_direction(DHT_GPIO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(DHT_GPIO, GPIO_PULLUP_ONLY);

    ets_delay_us(40); // стабилизация линии

    // Ответ датчика
    if (wait_for_level(0, 150) < 0) return -1;
    if (wait_for_level(1, 150) < 0) return -2;
    if (wait_for_level(0, 150) < 0) return -3;

    // Чтение 40 бит
    for (int i = 0; i < 40; i++) {
        if (wait_for_level(1, 100) < 0) return -4;

        int64_t start = esp_timer_get_time();
        if (wait_for_level(0, 100) < 0) return -5;

        int64_t pulse = esp_timer_get_time() - start;

        data[i / 8] <<= 1;
        if (pulse > 40) {
            data[i / 8] |= 1;
        }
    }

    // Проверка контрольной суммы
    uint8_t checksum = data[0] + data[1] + data[2] + data[3];
    if (checksum != data[4]) return -6;

    *humidity = data[0];
    *temperature = data[2];

    return 0;
}

void app_main(void)
{
    uint8_t temperature = 0;
    uint8_t humidity = 0;

    printf("\nDHT11 test started...\n");

    while (1) {
        int res = read_dht11(&temperature, &humidity);

        if (res == 0) {
            printf("✅ Temperature: %d°C\n", temperature);
            printf("✅ Humidity: %d%%\n\n", humidity);
        } else {
            printf("❌ DHT11 read error: %d\n\n", res);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
