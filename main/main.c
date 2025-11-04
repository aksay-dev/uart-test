
// Simple UART1 loopback test: TX GPIO17, RX GPIO16, 9600 8E1
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_err.h"
#include <string.h>

#define UART_TEST_PORT           UART_NUM_1
#define UART_TEST_TX_GPIO        (17)
#define UART_TEST_RX_GPIO        (16)
#define UART_TEST_BAUDRATE       (9600)

static const char *TAG = "UART_TEST";

void app_main(void) {
    const uart_config_t uart_config = {
        .baud_rate = UART_TEST_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_EVEN,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_param_config(UART_TEST_PORT, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(
        UART_TEST_PORT,
        UART_TEST_TX_GPIO,
        UART_TEST_RX_GPIO,
        UART_PIN_NO_CHANGE,
        UART_PIN_NO_CHANGE));

    // RX buffer 1024 bytes, no TX buffer, no event queue
    ESP_ERROR_CHECK(uart_driver_install(UART_TEST_PORT, 1024, 0, 0, NULL, 0));

    const char *test_str = "UART1 loopback test - 9600 8E1\r\n";
    int to_write = (int)strlen(test_str);

    while (1) {
        // Clear any pending RX data from previous iteration
        uart_flush_input(UART_TEST_PORT);

        int written = uart_write_bytes(UART_TEST_PORT, test_str, to_write);
        if (written != to_write) {
            ESP_LOGE(TAG, "Failed to queue all bytes for TX (%d/%d)", written, to_write);
        }

        // Ensure bytes are transmitted on the wire
        ESP_ERROR_CHECK(uart_wait_tx_done(UART_TEST_PORT, pdMS_TO_TICKS(1000)));

        // Read back what we sent (loopback RX<=TX)
        uint8_t rx_buf[128];
        int rx_len = uart_read_bytes(UART_TEST_PORT, rx_buf, sizeof(rx_buf) - 1, pdMS_TO_TICKS(1000));
        if (rx_len > 0) {
            rx_buf[rx_len] = '\0';
            ESP_LOGI(TAG, "RX(%d): %s", rx_len, (char *)rx_buf);
            if (rx_len == to_write && memcmp(rx_buf, test_str, to_write) == 0) {
                ESP_LOGI(TAG, "Loopback OK");
            } else {
                ESP_LOGE(TAG, "Loopback MISMATCH (tx=%d, rx=%d)", to_write, rx_len);
            }
        } else {
            ESP_LOGE(TAG, "RX timeout or error (len=%d)", rx_len);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
