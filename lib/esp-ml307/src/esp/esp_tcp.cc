#include "esp_tcp.h"

#include <esp_log.h>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "EspTcp";

EspTcp::EspTcp() : tcp_fd_(-1) {
}

EspTcp::~EspTcp() {
    Disconnect();
}

bool EspTcp::Connect(const std::string& host, int port) {
    struct sockaddr_in server_addr;
    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    // host is domain
    struct hostent *server = gethostbyname(host.c_str());
    if (server == NULL) {
        ESP_LOGE(TAG, "Failed to get host by name");
        return false;
    }
    memcpy(&server_addr.sin_addr, server->h_addr, server->h_length);

    tcp_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_fd_ < 0) {
        ESP_LOGE(TAG, "Failed to create socket");
        return false;
    }

    int ret = connect(tcp_fd_, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (ret < 0) {
        ESP_LOGE(TAG, "Failed to connect to %s:%d", host.c_str(), port);
        close(tcp_fd_);
        tcp_fd_ = -1;
        return false;
    }

    connected_ = true;
    receive_thread_ = std::thread(&EspTcp::ReceiveTask, this);
    return true;
}

void EspTcp::Disconnect() {
    if (tcp_fd_ != -1) {
        close(tcp_fd_);
        tcp_fd_ = -1;
    }
    connected_ = false;
    if (receive_thread_.joinable()) {
        receive_thread_.join();
    }
    
    // Call the disconnect callback
    if (disconnect_callback_) {
        disconnect_callback_();
    }
}

int EspTcp::Send(const std::string& data) {
    size_t total_sent = 0;
    size_t data_size = data.size();
    const char* data_ptr = data.data();
    int retry_count = 0;
    const int max_retries = 1000; // maximum retries, avoids an endless loop
    
    while (total_sent < data_size && retry_count < max_retries) {
        int ret = send(tcp_fd_, data_ptr + total_sent, data_size - total_sent, 0);
        
        if (ret > 0) {
            total_sent += ret;
            retry_count = 0; // reset the retry count after a successful send
            continue;
        }
        
        if (ret == 0) {
            // Connection closed
            connected_ = false;
            ESP_LOGE(TAG, "Connection closed during send");
            if (disconnect_callback_) {
                disconnect_callback_();
            }
            return total_sent;
        }
        
        // ret < 0, check the error type
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // Temporary error, wait a moment and retry
            retry_count++;
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        
        // Other error: treat the connection as failed
        connected_ = false;
        ESP_LOGE(TAG, "Send failed: ret=%d, errno=%d", ret, errno);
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

void EspTcp::ReceiveTask() {
    while (connected_) {
        std::string data;
        data.resize(1500);
        int ret = recv(tcp_fd_, data.data(), data.size(), 0);
        if (ret <= 0) {
            connected_ = false;
            // Call the disconnect callback when receiving fails or the connection drops
            if (disconnect_callback_) {
                disconnect_callback_();
            }
            break;
        }
        data.resize(ret);
        if (stream_callback_) {
            stream_callback_(std::move(data));
        }
    }
}



