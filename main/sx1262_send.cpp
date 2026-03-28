#include "sx1262_send.h"

// // Khởi tạo lớp giao tiếp phần cứng cho ESP-IDF (dùng SPI3_HOST hoặc SPI2_HOST)
// EspHal *hal = new EspHal(LORA_SCK, LORA_MISO, LORA_MOSI);

// // Khởi tạo đối tượng SX1262
// SX1262 radio = new Module(hal, LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);

void task_sx1262_send(void *pvParameters)
{
    // init
    state_Frame_t state_lora = SX_TX_START;
    uint8_t tx_buffer[256];
    size_t tx_len = 0;
    uint32_t lastTime = 0;
    int state = radio.begin(RF_FREQUENCY, RF_BANDWIDTH, RF_SPREADING_FACTOR,
                            RF_CODING_RATE, RF_SYNC_WORD, RF_TX_POWER,
                            RF_PREAMBLE_LEN, RF_TCXO_VOLTAGE, RF_USE_LDO);
    if (state == RADIOLIB_ERR_NONE)
    {
        printf("[MAIN] Khởi tạo SX1262 THÀNH CÔNG!\n");
    }
    else
    {
        printf("[MAIN] Khởi tạo THẤT BẠI, mã lỗi: %d\n", state);
        while (1)
        {
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        } // Treo hệ thống
    }
    while (1)
    {
        switch (state_lora)
        {
        case SX_TX_START:
            lastTime = xTaskGetTickCount();
            printf("Start prepare Frame!!!\n");
            if (1)
            {
                state_lora = SX_TX_IDLE;
            }

            break;
        case SX_TX_IDLE:

            if ((xTaskGetTickCount() - lastTime) >= (10000 / portTICK_PERIOD_MS))
            {
                lastTime = xTaskGetTickCount(); // Reset bộ đếm
                state_lora = NORMAL;
                printf("IDLE 10s period to send frame\n");
            }

            // tam thoi de normal => neu co ML hoac condition to check warning critical switch to CRITICAL FRAME
            break;

        case NORMAL:
        {
            SensorFrame_t *sensor = (SensorFrame_t *)tx_buffer;
            sensor->type = 0x01;
            sensor->node_id = 1;
            // sensor->packet_count = count;
            sensor->temperature = 2650;
            sensor->humidity = 850;
            sensor->battery_pct = 95;
            tx_len = sizeof(SensorFrame_t);

            if (1)
            {
                state_lora = SX_TRANSMIT;
            }
            printf("Success packet Normal\n");
            break;
        }
        case CRITICAL:
        { // Gói khẩn cấp
            AlertFrame_t *alert = (AlertFrame_t *)tx_buffer;
            alert->type = 0x02;
            alert->node_id = 1;
            // alert->packet_count = count;
            alert->error_code = 0xEE;
            tx_len = sizeof(AlertFrame_t);
            if (1)
            {
                state_lora = SX_TRANSMIT;
            }
            break;
        }
        case CONFIG:
            if (1)
            {
                state_lora = SX_TRANSMIT;
            }
            break;
        case SX_TRANSMIT:
            if (xSemaphoreTake(radioMutex, 10 / portTICK_PERIOD_MS) == pdTRUE)
            {
                printf("[TX FSM] Sending Frame : \n");
                for (int i = 0; i < tx_len; i++)
                {
                    // %02X in ra hệ Hex, viết hoa, ép đủ 2 ký tự (VD: 01, 0F, A5)
                    printf("%02X ", tx_buffer[i]);
                }
                printf("]\n");
                int state = radio.transmit(tx_buffer, tx_len);

                if (state == RADIOLIB_ERR_NONE)
                {
                    state_lora = SX_TX_IDLE; // Gửi thành công, quay về ngủ
                    printf("Sucess Transmit\n");
                }
                else
                {
                    printf("[TX FSM] Lỗi truyền: %d\n", state);
                    state_lora = SX_ERR; // Báo lỗi
                }
                xSemaphoreGive(radioMutex);
            }
            break;

        case SX_ERR:
            printf("ERROR SENDING\n");
            if (1)
            {
                state_lora = SX_TX_START;
            }
            break;
        default:
            state_lora = NORMAL;
            break;
        }
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}