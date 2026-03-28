// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "EspHal.h"
// #include <RadioLib.h>
// #include "driver/spi_master.h"
// #include "driver/gpio.h"

// // // Định nghĩa phần cứng (Thay bằng GPIO thực tế của ông)

// #define LORA_SCK 18
// #define LORA_MISO 19
// #define LORA_MOSI 23
// #define LORA_CS 5
// #define LORA_RST 4
// #define LORA_BUSY 22
// #define LORA_DIO1 21

// // Khởi tạo lớp giao tiếp phần cứng cho ESP-IDF (dùng SPI3_HOST hoặc SPI2_HOST)
// EspHal *hal = new EspHal(LORA_SCK, LORA_MISO, LORA_MOSI);

// // Khởi tạo đối tượng SX1262
// SX1262 radio = new Module(hal, LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);

// extern "C" void app_main(void)
// {
//     printf("Bắt đầu khởi tạo LoRa SX1262...\n");

//     // Khởi tạo SX1262 ở tần số 433.0 MHz (đổi nếu ông dùng 868 hoặc 915)
//     int state = radio.begin(868.0, 125.0, 9, 7, 0x12, 10, 8, 3.3, false);

//     if (state == RADIOLIB_ERR_NONE)
//     {
//         printf("Khởi tạo thành công!\n");
//     }
//     else
//     {
//         printf("Lỗi khởi tạo, mã lỗi: %d\n", state);
//         // Nếu lỗi, treo vòng lặp để debug
//         while (true)
//         {
//             vTaskDelay(1000 / portTICK_PERIOD_MS);
//         }
//     }

//     // Vòng lặp chính
//     while (true)
//     {
//         printf("Đang gửi gói tin...\n");
//         // Gửi chuỗi ký tự
//         state = radio.transmit("Hello from ESP32-IDF!");

//         if (state == RADIOLIB_ERR_NONE)
//         {
//             printf("Gửi thành công!\n");
//         }
//         else
//         {
//             printf("Gửi thất bại, mã lỗi: %d\n", state);
//         }

//         // Delay 5 giây trước khi gửi tiếp
//         vTaskDelay(5000 / portTICK_PERIOD_MS);
//     }
// }
// #include <stdio.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "driver/spi_master.h"
// #include "driver/gpio.h"
// #include <RadioLib.h>
// #include "EspHal.h"

// // Định nghĩa phần cứng (Phải khớp với dây cắm trên Node Nhận)
// // #define LORA_MOSI 23
// // #define LORA_MISO 19
// // #define LORA_SCK 18
// // #define LORA_CS 5
// // #define LORA_DIO1 21
// // #define LORA_RST 4
// // #define LORA_BUSY 22

// EspHal *hal = new EspHal(LORA_SCK, LORA_MISO, LORA_MOSI);
// SX1262 radio = new Module(hal, LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);

// extern "C" void app_main(void)
// {
//     printf("[SX1262] Bắt đầu khởi tạo Node Nhận...\n");

//     // LƯU Ý TỐI QUAN TRỌNG: Các tham số này PHẢI GIỐNG HỆT với Node Phát
//     // begin(freq, bw, sf, cr, syncWord, power, preambleLength, tcxoVoltage, useRegulatorLDO)
//     // Thay số 1.6 thành 0 ở tham số thứ 8
//     int state = radio.begin(868.0, 125.0, 9, 7, 0x12, 10, 8, 3.3, false);

//     if (state != RADIOLIB_ERR_NONE)
//     {
//         printf("Lỗi khởi tạo RF, mã lỗi: %d\n", state);
//         while (true)
//         {
//             vTaskDelay(1000 / portTICK_PERIOD_MS);
//         }
//     }

//     printf("Khởi tạo thành công. Đang lắng nghe tín hiệu...\n");

//     // Bộ đệm chứa dữ liệu nhận (SX1262 hỗ trợ payload tối đa 256 bytes)
//     uint8_t rx_buffer[256];

//     while (true)
//     {
//         // Hàm receive() sẽ block task cho đến khi nhận được gói tin hoặc xảy ra lỗi
//         // Truyền 0 vào tham số thứ 2 để thư viện tự động đọc toàn bộ chiều dài gói tin
//         state = radio.receive(rx_buffer, 0);

//         if (state == RADIOLIB_ERR_NONE)
//         {
//             // Lấy kích thước thực tế của gói tin vừa nhận
//             int len = radio.getPacketLength();

//             // Thêm ký tự kết thúc chuỗi để in ra màn hình an toàn
//             rx_buffer[len] = '\0';

//             printf("\n--- GÓI TIN MỚI ---\n");
//             printf("Dữ liệu (%d bytes): %s\n", len, (char *)rx_buffer);

//             // In thông số chất lượng đường truyền (Link Budget)
//             // RSSI (Received Signal Strength Indicator): Càng gần 0 càng mạnh (vd: -50dBm tốt hơn -100dBm)
//             // SNR (Signal-to-Noise Ratio): Tỷ số tín hiệu/nhiễu. > 0 là tín hiệu rất rõ.
//             printf("RSSI: %.2f dBm | SNR: %.2f dB\n", radio.getRSSI(), radio.getSNR());
//         }
//         else if (state == RADIOLIB_ERR_RX_TIMEOUT)
//         {
//             // Hết thời gian chờ (Timeout), không làm gì cả, vòng lặp sẽ tiếp tục
//             // printf(".");
//         }
//         else if (state == RADIOLIB_ERR_CRC_MISMATCH)
//         {
//             // Lỗi cực kỳ phổ biến trong LoRa: Bắt được sóng nhưng dữ liệu bị nhiễu làm sai lệch bit
//             printf("Cảnh báo: Lỗi CRC! Dữ liệu bị hỏng trong không gian.\n");
//         }
//         else
//         {
//             printf("Lỗi hệ thống, mã lỗi: %d\n", state);
//         }

//         // Nhường CPU cho hệ điều hành xử lý các task khác
//         vTaskDelay(10 / portTICK_PERIOD_MS);
//     }
// }

#include "sx1262_receive.h"
#include "sx1262_send.h"
#include "global.h"
EspHal *hal = new EspHal(LORA_SCK, LORA_MISO, LORA_MOSI);
SX1262 radio = new Module(hal, LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);
SemaphoreHandle_t radioMutex = NULL;
static void init_system()
{
    radioMutex = xSemaphoreCreateMutex();
}
extern "C" void app_main(void)
{
    init_system();

    xTaskCreate(task_sx1262_receive, "Lora RX", 4096, NULL, 5, NULL);
    // xTaskCreate(task_sx1262_send, "Lora TX", 4096, NULL, 5, NULL);
}