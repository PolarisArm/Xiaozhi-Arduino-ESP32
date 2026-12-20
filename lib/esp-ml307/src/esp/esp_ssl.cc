#include "esp_ssl.h"
#include <esp_log.h>
#include <esp_crt_bundle.h>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "EspSsl";

EspSsl::EspSsl() {
    tls_client_ = esp_tls_init();
}

EspSsl::~EspSsl() {
    Disconnect();
}

bool EspSsl::Connect(const std::string& host, int port) {
    // Make sure an existing connection is closed first
    if (connected_) {
        Disconnect();
    }
    
    if (!tls_client_) {
        tls_client_ = esp_tls_init();
        if (!tls_client_) {
            ESP_LOGE(TAG, "Failed to initialize TLS");
            return false;
        }
    }

    esp_tls_cfg_t cfg = {};
    cfg.crt_bundle_attach = esp_crt_bundle_attach;

    int ret = esp_tls_conn_new_sync(host.c_str(), host.length(), port, &cfg, tls_client_);
    if (ret != 1) {
        ESP_LOGE(TAG, "Failed to connect to %s:%d", host.c_str(), port);
        return false;
    }

    connected_ = true;
    receive_thread_ = std::thread(&EspSsl::ReceiveTask, this);
    return true;
}

void EspSsl::Disconnect() {
    connected_ = false;
    
    if (receive_thread_.joinable()) {
        receive_thread_.join();
    }
    
    if (tls_client_) {
        esp_tls_conn_destroy(tls_client_);
        tls_client_ = nullptr;
    }
}

int EspSsl::Send(const std::string& data) {
    size_t total_sent = 0;
    size_t data_size = data.size();
    const char* data_ptr = data.data();
    int retry_count = 0;
    const int max_retries = 100; // maximum retries, avoids an endless loop
    
    while (total_sent < data_size && retry_count < max_retries) {
        int ret = esp_tls_conn_write(tls_client_, data_ptr + total_sent, data_size - total_sent);
        
        if (ret > 0) {
            total_sent += ret;
            retry_count = 0; // reset the retry count after a successful send
            continue;
        }
        
        if (ret == ESP_TLS_ERR_SSL_WANT_WRITE) {
            // TLS needs more time, wait a moment and retry
            retry_count++;
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        
        // Other error: treat the connection as failed
        connected_ = false;
        ESP_LOGE(TAG, "SSL send failed: %d", ret);
        if (disconnect_callback_) {
            disconnect_callback_();
        }
        return total_sent;
    }
    
    if (retry_count >= max_retries) {
        ESP_LOGW(TAG, "Exceed max retries");
    }
    
    return total_sent;
}

void EspSsl::ReceiveTask() {
    while (connected_) {
        std::string data;
        data.resize(1500);
        int ret = esp_tls_conn_read(tls_client_, data.data(), data.size());
        if (ret == ESP_TLS_ERR_SSL_WANT_READ) {
            // Need more data, keep waiting
            continue;
        }
        
        if (ret < 0) {
            connected_ = false;
            ESP_LOGE(TAG, "SSL receive failed: %d", ret);
            // Call the disconnect callback when receiving fails
            if (disconnect_callback_) {
                disconnect_callback_();
            }
            break;
        } else if (ret == 0) {
            // Connection closed normally
            connected_ = false;
            break;
        }
        
        data.resize(ret);
        if (stream_callback_) {
            stream_callback_(std::move(data));
        }
    }
}
