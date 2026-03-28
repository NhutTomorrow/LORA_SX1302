#pragma once
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "EspHal.h"
#include <RadioLib.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"

// // Định nghĩa phần cứng (connect with esp32 node mcu and devkit v1)

#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS 5
#define LORA_RST 4
#define LORA_BUSY 22
#define LORA_DIO1 21

// --- LORA RF CONFIGURATION ---
#define RF_FREQUENCY 868.0    // MHz (Đảm bảo khớp phần cứng)
#define RF_BANDWIDTH 125.0    // kHz
#define RF_SPREADING_FACTOR 9 // 5-12
#define RF_CODING_RATE 7      // 5-8 (4/5 to 4/8)
#define RF_SYNC_WORD 0x12     // 0x12 P2P, 0x34 LoRaWAN
#define RF_TX_POWER 10        // dBm (Max 22)
#define RF_PREAMBLE_LEN 8     // Symbols
#define RF_TCXO_VOLTAGE 3.3   // V (0 for XTAL, 1.6-3.3 for TCXO)
#define RF_USE_LDO false      // true: an toàn nhất cho module giá rẻ
// radio.begin(868.0, 125.0, 9, 7, 0x12, 10, 8, 3.3, false);
// LED DEBUG
#define LED_GPIO GPIO_NUM_2

// struct send and receive
#pragma pack(push, 1)
typedef struct
{
    uint8_t type;    // 0x01: sensor định kỳ, 0x02: Gói cảnh báo khẩn cấp, 0x03: Gói lệnh cấu hình từ Gateway gửi ngược xuống Node.
    uint8_t node_id; // 1 byte: ID
    // uint32_t packet_count; // 4 bytes: Bộ đếm

    // Khối Dữ liệu Sensor
    int16_t temperature; // 2 bytes: Nhiệt độ (* 100) -> Gửi 2654
    uint16_t humidity;   // 2 bytes: Độ ẩm (* 10)    -> Gửi 852
    uint8_t battery_pct; // 1 byte: Phần trăm pin (0-100)

} SensorFrame_t; // Tổng cộng chỉ tốn 10 bytes! (Truyền qua không khí cực nhanh)

typedef struct
{
    uint8_t type; // Luôn là 0x02
    uint8_t node_id;
    uint32_t packet_count;
    uint8_t error_code; // Mã lỗi: 0xEE (Quá nhiệt), 0xFF (Hỏng cảm biến)
} AlertFrame_t;

typedef enum
{
    NORMAL,
    CRITICAL,
    CONFIG,
    SX_TRANSMIT,
    SX_ERR,
    SX_TX_START,
    SX_TX_IDLE
} state_Frame_t;
typedef enum
{
    RX_STATE_INIT,
    RX_STATE_LISTEN,
    RX_STATE_PACKET,
    RX_STATE_PACKET_NORMAL,
    RX_STATE_PACKET_CRITICAL,
    RX_STATE_PACKET_CONFIG,
    RX_STATE_ERROR
} RxFsmState_t;
#pragma pack(pop)
extern SemaphoreHandle_t radioMutex;