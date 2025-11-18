#include "freertos/FreeRTOS.h" // FreeRTOS
#include "freertos/task.h" // Tasks
#include "driver/gpio.h" // GPIO
#include "esp_log.h" // Logging
#include "esp_http_client.h" // HTTP

#define RELAY_GPIO GPIO_NUM_26 // Relay control
static const char *TAG = "ASSIST"; // Tag
static int backoff_ms = 2000; // Initial backoff

static void webhook_task(void *arg) { // Task to poll webhook
  esp_http_client_config_t cfg = { .url = "https://maker.ifttt.com/trigger/demo/with/key/REPLACE" }; // IFTTT demo
  esp_http_client_handle_t client = esp_http_client_init(&cfg); // Init
  while (true) { // Loop
    if (esp_http_client_perform(client) == ESP_OK) { // Perform
      int code = esp_http_client_get_status_code(client); // Status
      gpio_set_level(RELAY_GPIO, code == 200); // Drive relay ON when HTTP 200
      ESP_LOGI(TAG, "Webhook status=%d relay=%d", code, code==200); // Log
      backoff_ms = 2000; // Reset backoff
      vTaskDelay(pdMS_TO_TICKS(5000)); // Normal interval
    } else { // On error
      ESP_LOGW(TAG, "Webhook failed, backoff=%dms", backoff_ms); // Warn
      vTaskDelay(pdMS_TO_TICKS(backoff_ms)); // Backoff delay
      backoff_ms = backoff_ms < 60000 ? backoff_ms * 2 : 60000; // Exponential backoff
    } // End if
  } // End loop
} // End task

void app_main(void) { // Entry
  gpio_set_direction(RELAY_GPIO, GPIO_MODE_OUTPUT); // Relay output
  ESP_LOGI(TAG, "Google Assistant control ready"); // Log
  xTaskCreate(webhook_task, "hook", 4096, NULL, 5, NULL); // Create task
} // End app_main

