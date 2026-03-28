#include "sx1262_receive.h"
// // Khởi tạo lớp giao tiếp phần cứng cho ESP-IDF (dùng SPI3_HOST hoặc SPI2_HOST)
// EspHal *hal = new EspHal(LORA_SCK, LORA_MISO, LORA_MOSI);

// // Khởi tạo đối tượng SX1262
// SX1262 radio = new Module(hal, LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);

void task_sx1262_receive(void *pvParameters)
{
    // init
    RxFsmState_t rxState = RX_STATE_INIT;
    uint8_t rx_buffer[256];
    int bytes_received = 0;
    int rf_status = 0;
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
            vTaskDelay(2000 / portTICK_PERIOD_MS);
        }
    }

    while (1)
    {
        switch (rxState)
        {
        case RX_STATE_INIT:
            gpio_reset_pin(LED_GPIO);
            gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
            gpio_set_level(LED_GPIO, 0);

            // 1. Cấu hình chân DIO1 làm chân Input để đọc cờ báo có sóng
            gpio_reset_pin((gpio_num_t)LORA_DIO1);
            gpio_set_direction((gpio_num_t)LORA_DIO1, GPIO_MODE_INPUT);

            // 2. Ra lệnh cho chip chuyển sang chế độ Lắng nghe nền
            if (xSemaphoreTake(radioMutex, portMAX_DELAY) == pdTRUE)
            {
                radio.startReceive();
                xSemaphoreGive(radioMutex);
            }
            rxState = RX_STATE_LISTEN;
            // 2. Ra lệnh cho chip chuyển sang chế độ Lắng nghe nền
            if (xSemaphoreTake(radioMutex, portMAX_DELAY) == pdTRUE)
            {
                radio.startReceive();
                xSemaphoreGive(radioMutex);
            }
            break;

        case RX_STATE_LISTEN:
            if (gpio_get_level((gpio_num_t)LORA_DIO1) == 1)
            {
                if (xSemaphoreTake(radioMutex, 10 / portTICK_PERIOD_MS) == pdTRUE)
                {
                    printf("Chờ nhận tín hiệu!!!\n");
                    // Lắng nghe với timeout 100ms
                    rf_status = radio.readData(rx_buffer, 256);

                    if (rf_status == RADIOLIB_ERR_NONE)
                    {
                        if (rx_buffer[0] == 0x01)
                        {
                            bytes_received = sizeof(SensorFrame_t); // Ép độ dài là 11
                        }
                        else if (rx_buffer[0] == 0x02)
                        {
                            bytes_received = sizeof(AlertFrame_t); // Ép độ dài là 7
                        }
                        else
                        {
                            bytes_received = 256; // Tạm lấy max nếu không biết
                        }
                        rxState = RX_STATE_PACKET; // Có data, chuyển state xử lý
                    }
                    else if (rf_status != RADIOLIB_ERR_RX_TIMEOUT)
                    {
                        rxState = RX_STATE_ERROR; // Có lỗi phần cứng (như CRC sai)
                    }
                    else if (state == RADIOLIB_ERR_CRC_MISMATCH)
                    {
                        // Lỗi cực kỳ phổ biến trong LoRa: Bắt được sóng nhưng dữ liệu bị nhiễu làm sai lệch bit
                        printf("Cảnh báo: Lỗi CRC! Dữ liệu bị hỏng trong không gian.\n");
                    }
                    else
                    {
                        printf("Lỗi hệ thống, mã lỗi: %d\n", state);
                    }

                    xSemaphoreGive(radioMutex);
                }
            }
            break;

        case RX_STATE_PACKET:
            // Ở state này, ta thoải mái xử lý logic nặng mà không sợ kẹt bus SPI
            if (bytes_received > 0)
            {
                uint8_t packet_type = rx_buffer[0];
                printf("\n--- GÓI TIN MỚI ---\n");

                if (packet_type == 0x01 && bytes_received == sizeof(SensorFrame_t))
                {
                    SensorFrame_t *frame = (SensorFrame_t *)rx_buffer;
                    int i;
                    for (i = 0; i < bytes_received; i++)
                    {
                        printf("%02X ", rx_buffer[i]);
                    }
                    printf("\n");
                    printf("[RX FSM] Sensor | ID: %d | Temp: %.2f °C\n", frame->node_id, frame->temperature / 100.0);
                    gpio_set_level(LED_GPIO, 0); // Tắt báo động
                }
                else if (packet_type == 0x02 && bytes_received == sizeof(AlertFrame_t))
                {
                    AlertFrame_t *alert = (AlertFrame_t *)rx_buffer;
                    printf("[RX FSM] ALARM ⚠️ | Lỗi: 0x%02X\n", alert->error_code);
                    gpio_set_level(LED_GPIO, 1); // Bật còi/LED
                }
            }
            rxState = RX_STATE_LISTEN; // Xử lý xong, quay lại hứng data tiếp
            break;

        case RX_STATE_ERROR:
            printf("[RX FSM] Lỗi thu tín hiệu (Mã: %d). Bỏ qua gói tin.\n", rf_status);
            rxState = RX_STATE_LISTEN; // Bỏ qua lỗi, tiếp tục nghe
            break;
        default:
            break;
        }
        vTaskDelay(10 / portTICK_PERIOD_MS); // Nhường CPU
    }
}
