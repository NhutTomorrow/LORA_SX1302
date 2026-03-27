#ifndef LORA_SX1262_H
#define LORA_SX1262_H

#include "RadioLib.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LORA_BUSY   22
#define LORA_RST     4
#define LORA_DIO1   21
#define LORA_MISO   19
#define LORA_MOSI   23
#define LORA_SCK    18
#define LORA_CS      5

extern SX1262* node;

void init_lora_sx1262();
void task_lora_transmit(void* pvParameters);
void task_lora_receive(void* pvParameters);

#endif 