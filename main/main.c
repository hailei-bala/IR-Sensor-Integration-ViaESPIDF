
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "nvs_flash.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define IR_SENSOR_PIN GPIO_NUM_4

static esp_err_t page_handler(httpd_req_t *req)
{
    int detected = (gpio_get_level(IR_SENSOR_PIN) == 0);
    char page[160];

    snprintf(page, sizeof(page),
        "<html><meta http-equiv='refresh' content='1'>"
        "<h2>IR Sensor: %s</h2></html>",
        detected ? "OBJECT DETECTED" : "NO OBJECT");

    httpd_resp_set_type(req, "text/html");
    return httpd_resp_sendstr(req, page);
}

void app_main(void)
{
    // Initialize IR sensor
    gpio_config_t ir = {
        .pin_bit_mask = (1ULL << IR_SENSOR_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&ir));

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize Wi-Fi access point
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi = {
        .ap = {
            .ssid = "IR_ESP32",
            .password = "12345678",
            .authmode = WIFI_AUTH_WPA2_PSK,
            .max_connection = 1
        }
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Start HTTP server
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(httpd_start(&server, &config));

    httpd_uri_t uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = page_handler
    };

    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uri));

    printf("Connect to IR_ESP32 and open http://192.168.4.1\n");

    // Display readings in the serial monitor
    while (1) {
        int detected = (gpio_get_level(IR_SENSOR_PIN) == 0);
        printf("IR Sensor: %s\n",
               detected ? "OBJECT DETECTED" : "NO OBJECT");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
