#include "lora_sx1262.h"
#include "EspHal.h"

static const char* TAG = "LoRa_SX1262_Node";

SX1262* node;

void init_lora_sx1262() {
  // initialize SX1262
  EspHal* hal = new EspHal(LORA_SCK, LORA_MISO, LORA_MOSI);
  node = new SX1262(new Module(hal, LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY));
  int16_t state = node->begin(868.0, 125.0, 9, 7, RADIOLIB_SX126X_SYNC_WORD_PRIVATE, 6, 8, 3.3, false);
  if(state != RADIOLIB_ERR_NONE) {
    ESP_LOGI(TAG, "Failed to initialize LoRa module! Error code: %d", state);
    while(true);
  }
}

void task_lora_transmit(void* pvParameters) {
    while(true) {
        // transmit data
        int16_t state = node->transmit("Hello World!");
        if(state == RADIOLIB_ERR_NONE) {
            ESP_LOGI(TAG, "Packet transmitted successfully!");
        } else {
            ESP_LOGI(TAG, "Failed to transmit packet! Error code: %d", state);
        }
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}

void task_lora_receive(void* pvParameters) {
    while(true) {
        // receive data
        uint8_t str[256] = {0};
        int16_t state = node->receive(str, 256);
        if(state == RADIOLIB_ERR_NONE) {
            ESP_LOGI(TAG, "Packet received successfully! Data: %s", (char*)str);
        } else if(state == RADIOLIB_ERR_RX_TIMEOUT) {
            ESP_LOGI(TAG, "No packet received (timeout)");
        } else {
            ESP_LOGI(TAG, "Failed to receive packet! Error code: %d", state);
        }
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}