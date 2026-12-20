#include "http_client.h"
#include "network_interface.h"
#include <esp_log.h>
#include <cstring>
#include <cstdlib>
#include <sstream>
#include <chrono>
#include <algorithm>
#include <cctype>

static const char *TAG = "HttpClient";

HttpClient::HttpClient(XiaozhiNetworkInterface* network, int connect_id) : network_(network), connect_id_(connect_id) {
    event_group_handle_ = xEventGroupCreate();
}

HttpClient::~HttpClient() {
    if (connected_) {
        Close();
    }
    tcp_.reset();
    vEventGroupDelete(event_group_handle_);
}

void HttpClient::SetTimeout(int timeout_ms) {
    timeout_ms_ = timeout_ms;
}

void HttpClient::SetHeader(const std::string& key, const std::string& value) {
    headers_[key] = value;
}

void HttpClient::SetContent(std::string&& content) {
    content_ = std::move(content);
}

bool HttpClient::ParseUrl(const std::string& url) {
    // Parse the URL: protocol://host:port/path
    size_t protocol_end = url.find("://");
    if (protocol_end == std::string::npos) {
        ESP_LOGE(TAG, "Invalid URL format: %s", url.c_str());
        return false;
    }
    
    protocol_ = url.substr(0, protocol_end);
    std::transform(protocol_.begin(), protocol_.end(), protocol_.begin(), ::tolower);
    
    size_t host_start = protocol_end + 3;
    size_t path_start = url.find("/", host_start);
    size_t port_start = url.find(":", host_start);
    
    // Default port
    if (protocol_ == "https") {
        port_ = 443;
    } else {
        port_ = 80;
    }
    
    if (path_start == std::string::npos) {
        path_ = "/";
        if (port_start != std::string::npos) {
            host_ = url.substr(host_start, port_start - host_start);
            std::string port_str = url.substr(port_start + 1);
            char* endptr;
            long port = strtol(port_str.c_str(), &endptr, 10);
            if (endptr != port_str.c_str() && *endptr == '\0' && port > 0 && port <= 65535) {
                port_ = static_cast<int>(port);
            } else {
                ESP_LOGE(TAG, "Invalid port: %s", port_str.c_str());
                return false;
            }
        } else {
            host_ = url.substr(host_start);
        }
    } else {
        path_ = url.substr(path_start);
        if (port_start != std::string::npos && port_start < path_start) {
            host_ = url.substr(host_start, port_start - host_start);
            std::string port_str = url.substr(port_start + 1, path_start - port_start - 1);
            char* endptr;
            long port = strtol(port_str.c_str(), &endptr, 10);
            if (endptr != port_str.c_str() && *endptr == '\0' && port > 0 && port <= 65535) {
                port_ = static_cast<int>(port);
            } else {
                ESP_LOGE(TAG, "Invalid port: %s", port_str.c_str());
                return false;
            }
        } else {
            host_ = url.substr(host_start, path_start - host_start);
        }
    }
    
    ESP_LOGD(TAG, "Parsed URL: protocol=%s, host=%s, port=%d, path=%s", 
             protocol_.c_str(), host_.c_str(), port_, path_.c_str());
    return true;
}

std::string HttpClient::BuildHttpRequest() {
    std::ostringstream request;
    
    // Request line
    request << method_ << " " << path_ << " HTTP/1.1\r\n";
    
    // Host header
    request << "Host: " << host_;
    if ((protocol_ == "http" && port_ != 80) || (protocol_ == "https" && port_ != 443)) {
        request << ":" << port_;
    }
    request << "\r\n";
    
    // User-defined headers
    for (const auto& [key, value] : headers_) {
        request << key << ": " << value << "\r\n";
    }
    
    // Content headers
    bool has_content = content_.has_value() && !content_->empty();
    if (has_content) {
        request << "Content-Length: " << content_->size() << "\r\n";
    } else if (method_ == "POST" || method_ == "PUT") {
        if (request_chunked_) {
            request << "Transfer-Encoding: chunked\r\n";
        } else {
            request << "Content-Length: 0\r\n";
        }
    }
    
    // Connection control
    request << "Connection: close\r\n";
    
    // End of headers
    request << "\r\n";
    
    // Request body
    if (has_content) {
        request << *content_;
    }
    
    return request.str();
}

bool HttpClient::Open(const std::string& method, const std::string& url) {
    method_ = method;
    url_ = url;
    
    // Reset state
    status_code_ = -1;
    response_headers_.clear();
    {
        std::lock_guard<std::mutex> read_lock(read_mutex_);
        body_chunks_.clear();
    }
    body_offset_ = 0;
    content_length_ = 0;
    total_body_received_ = 0;
    eof_ = false;
    headers_received_ = false;
    response_chunked_ = false;
    parse_state_ = ParseState::STATUS_LINE;
    chunk_size_ = 0;
    chunk_received_ = 0;
    rx_buffer_.clear();
    
    xEventGroupClearBits(event_group_handle_, 
                         EC801E_HTTP_EVENT_HEADERS_RECEIVED | 
                         EC801E_HTTP_EVENT_BODY_RECEIVED | 
                         EC801E_HTTP_EVENT_ERROR | 
                         EC801E_HTTP_EVENT_COMPLETE);
    
    // Parse the URL
    if (!ParseUrl(url)) {
        return false;
    }
    
    // Open the TCP connection
    if (protocol_ == "https") {
        tcp_.reset(network_->CreateSsl(connect_id_));
    } else {
        tcp_.reset(network_->CreateTcp(connect_id_));
    }
    
    // Set the TCP data receive callback
    tcp_->OnStream([this](const std::string& data) {
        OnTcpData(data);
    });
    
    // Set the TCP disconnect callback
    tcp_->OnDisconnected([this]() {
        OnTcpDisconnected();
    });
    if (!tcp_->Connect(host_, port_)) {
        ESP_LOGE(TAG, "TCP connection failed");
        return false;
    }
    
    connected_ = true;
    
    // Build and send the HTTP request
    std::string http_request = BuildHttpRequest();
    if (tcp_->Send(http_request) <= 0) {
        ESP_LOGE(TAG, "Send HTTP request failed");
        tcp_->Disconnect();
        connected_ = false;
        return false;
    }
    
    // Check whether chunked mode is used
    request_chunked_ = (method_ == "POST" || method_ == "PUT") && !content_.has_value();
    
    return true;
}

void HttpClient::Close() {
    if (!connected_) {
        return;
    }
    
    connected_ = false;
    tcp_->Disconnect();
    
    eof_ = true;
    cv_.notify_all();
    ESP_LOGD(TAG, "HTTP connection closed");
}

void HttpClient::OnTcpData(const std::string& data) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check the size of body_chunks_ and block when it exceeds 8 KB
    {
        std::unique_lock<std::mutex> read_lock(read_mutex_);
        write_cv_.wait(read_lock, [this, &data] {
            size_t total_size = data.size();
            for (const auto& chunk : body_chunks_) {
                total_size += chunk.data.size();
            }
            return total_size < MAX_BODY_CHUNKS_SIZE || !connected_;
        });
    }
    
    rx_buffer_.append(data);
    ProcessReceivedData();
    cv_.notify_one();
}

void HttpClient::OnTcpDisconnected() {
    std::lock_guard<std::mutex> lock(mutex_);
    connected_ = false;
    eof_ = true;
    cv_.notify_all();  // wake all waiting readers
}

void HttpClient::ProcessReceivedData() {
    while (!rx_buffer_.empty() && parse_state_ != ParseState::COMPLETE) {
        switch (parse_state_) {
            case ParseState::STATUS_LINE: {
                if (!HasCompleteLine(rx_buffer_)) return;  // need more data
                
                std::string line = GetNextLine(rx_buffer_);
                
                if (ParseStatusLine(line)) {
                    parse_state_ = ParseState::HEADERS;
                } else {
                    SetError();
                    return;
                }
                break;
            }
            
            case ParseState::HEADERS: {
                if (!HasCompleteLine(rx_buffer_)) return;  // need more data
                
                std::string line = GetNextLine(rx_buffer_);
                
                // Check for an empty line (end of headers)
                // GetNextLine already removed the \r, so an empty line is empty()
                if (line.empty()) {
                    // Check for chunked encoding
                    auto it = response_headers_.find("Transfer-Encoding");
                    if (it != response_headers_.end() && 
                        it->second.find("chunked") != std::string::npos) {
                        response_chunked_ = true;
                        parse_state_ = ParseState::CHUNK_SIZE;
                    } else {
                        parse_state_ = ParseState::BODY;
                        auto cl_it = response_headers_.find("Content-Length");
                        if (cl_it != response_headers_.end()) {
                            char* endptr;
                            unsigned long length = strtoul(cl_it->second.c_str(), &endptr, 10);
                            if (endptr != cl_it->second.c_str() && *endptr == '\0') {
                                content_length_ = static_cast<size_t>(length);
                            } else {
                                ESP_LOGE(TAG, "Invalid Content-Length: %s", cl_it->second.c_str());
                                content_length_ = 0;
                            }
                        }
                    }
                    // End of headers
                    headers_received_ = true;
                    xEventGroupSetBits(event_group_handle_, EC801E_HTTP_EVENT_HEADERS_RECEIVED);
                } else {
                    if (!ParseHeaderLine(line)) {
                        SetError();
                        return;
                    }
                }
                break;
            }
            
            case ParseState::BODY: {
                if (response_chunked_) {
                    ParseChunkedBody(rx_buffer_);
                } else {
                    ParseRegularBody(rx_buffer_);
                }
                break;
            }
            
            case ParseState::CHUNK_SIZE: {
                if (!HasCompleteLine(rx_buffer_)) return;  // need more data
                
                std::string line = GetNextLine(rx_buffer_);
                
                chunk_size_ = ParseChunkSize(line);
                chunk_received_ = 0;
                
                if (chunk_size_ == 0) {
                    parse_state_ = ParseState::CHUNK_TRAILER;
                } else {
                    parse_state_ = ParseState::CHUNK_DATA;
                }
                break;
            }
            
            case ParseState::CHUNK_DATA: {
                size_t available = std::min(rx_buffer_.size(), chunk_size_ - chunk_received_);
                if (available > 0) {
                    std::string chunk_data = rx_buffer_.substr(0, available);
                    AddBodyData(std::move(chunk_data));  // use move semantics to avoid a copy
                    total_body_received_ += available;  // add up the received bytes
                    rx_buffer_.erase(0, available);
                    chunk_received_ += available;
                    
                    if (chunk_received_ == chunk_size_) {
                        // Skip the CRLF after the chunk
                        if (rx_buffer_.size() >= 2 && rx_buffer_.substr(0, 2) == "\r\n") {
                            rx_buffer_.erase(0, 2);
                        }
                        parse_state_ = ParseState::CHUNK_SIZE;
                    }
                }
                if (available == 0) return;  // need more data
                break;
            }
            
            case ParseState::CHUNK_TRAILER: {
                if (!HasCompleteLine(rx_buffer_)) return;  // need more data
                
                std::string line = GetNextLine(rx_buffer_);
                
                if (line.empty()) {
                    parse_state_ = ParseState::COMPLETE;
                    eof_ = true;
                    xEventGroupSetBits(event_group_handle_, EC801E_HTTP_EVENT_COMPLETE);
                }
                // Ignore trailer headers
                break;
            }
            
            case ParseState::COMPLETE:
                return;
        }
    }
    
    // Check whether the body is complete (non-chunked mode)
    if (parse_state_ == ParseState::BODY && !response_chunked_ && 
        content_length_ > 0 && total_body_received_ >= content_length_) {
        parse_state_ = ParseState::COMPLETE;
        eof_ = true;
        xEventGroupSetBits(event_group_handle_, EC801E_HTTP_EVENT_COMPLETE);
        ESP_LOGD(TAG, "HTTP response body received: %u/%u bytes", total_body_received_, content_length_);
    }
}

bool HttpClient::ParseStatusLine(const std::string& line) {
    // HTTP/1.1 200 OK
    std::istringstream iss(line);
    std::string version, status_str, reason;
    
    if (!(iss >> version >> status_str)) {
        ESP_LOGE(TAG, "Invalid status line: %s", line.c_str());
        return false;
    }
    
    std::getline(iss, reason);  // take the rest as the reason phrase
    
    // Parse the status code safely
    char* endptr;
    long status = strtol(status_str.c_str(), &endptr, 10);
    
    if (endptr == status_str.c_str() || *endptr != '\0' || status < 100 || status > 999) {
        ESP_LOGE(TAG, "Parse status code failed: %s", status_str.c_str());
        return false;
    }
    
    status_code_ = static_cast<int>(status);
    ESP_LOGD(TAG, "HTTP status code: %d", status_code_);
    return true;
}

bool HttpClient::ParseHeaderLine(const std::string& line) {
    size_t colon_pos = line.find(':');
    if (colon_pos == std::string::npos) {
        ESP_LOGE(TAG, "Invalid header line: %s", line.c_str());
        return false;
    }
    
    std::string key = line.substr(0, colon_pos);
    std::string value = line.substr(colon_pos + 1);
    
    // Trim spaces at both ends
    key.erase(0, key.find_first_not_of(" \t"));
    key.erase(key.find_last_not_of(" \t") + 1);
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \t\r\n") + 1);
    
    response_headers_[key] = value;
    
    return true;
}

void HttpClient::ParseChunkedBody(const std::string& data) {
    // The chunked body is handled by the state machine in ProcessReceivedData
}

void HttpClient::ParseRegularBody(const std::string& data) {
    if (!data.empty()) {
        AddBodyData(data);  // add the data with the new method
        total_body_received_ += data.size();  // add up the received bytes
        rx_buffer_.clear();
    }
}

size_t HttpClient::ParseChunkSize(const std::string& chunk_size_line) {
    // Parse the chunk size (hexadecimal)
    std::string size_str = chunk_size_line;
    
    // Remove the CRLF and any extensions
    size_t semi_pos = size_str.find(';');
    if (semi_pos != std::string::npos) {
        size_str = size_str.substr(0, semi_pos);
    }
    
    size_str.erase(size_str.find_last_not_of(" \t\r\n") + 1);
    
    // Parse the hexadecimal chunk size safely
    char* endptr;
    unsigned long chunk_size = strtoul(size_str.c_str(), &endptr, 16);
    
    if (endptr == size_str.c_str() || *endptr != '\0') {
        ESP_LOGE(TAG, "Parse chunk size failed: %s", size_str.c_str());
        return 0;
    }
    
    return static_cast<size_t>(chunk_size);
}

std::string HttpClient::GetNextLine(std::string& buffer) {
    size_t pos = buffer.find('\n');
    if (pos == std::string::npos) {
        return "";  // no complete line
    }
    
    std::string line = buffer.substr(0, pos);
    buffer.erase(0, pos + 1);
    
    // Remove the CR
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    
    return line;
}

bool HttpClient::HasCompleteLine(const std::string& buffer) {
    return buffer.find('\n') != std::string::npos;
}

void HttpClient::SetError() {
    ESP_LOGE(TAG, "HTTP parse error");
    xEventGroupSetBits(event_group_handle_, EC801E_HTTP_EVENT_ERROR);
}

int HttpClient::Read(char* buffer, size_t buffer_size) {
    std::unique_lock<std::mutex> read_lock(read_mutex_);
    
    // If the end of the data was reached and there is no more, return 0
    if (eof_ && body_chunks_.empty()) {
        return 0;
    }
    
    // If data can be read, return it
    while (!body_chunks_.empty()) {
        auto& front_chunk = body_chunks_.front();
        size_t bytes_read = front_chunk.read(buffer, buffer_size);
        
        if (bytes_read > 0) {
            // If the current chunk was read completely, remove it
            if (front_chunk.empty()) {
                body_chunks_.pop_front();
            }
            // Wake waiting writers
            write_cv_.notify_one();
            return static_cast<int>(bytes_read);
        }
        
        // If the chunk is empty, remove it and go to the next one
        body_chunks_.pop_front();
    }
    
    // If the connection is closed and there is no data, return 0
    if (!connected_) {
        return 0;
    }
    
    // Wait for data or for the connection to close
    auto timeout = std::chrono::milliseconds(timeout_ms_);
    bool received = cv_.wait_for(read_lock, timeout, [this] { 
        return !body_chunks_.empty() || eof_ || !connected_; 
    });
    
    if (!received) {
        ESP_LOGE(TAG, "Wait for HTTP content receive timeout");
        return -1;
    }
    
    // Check again whether data can be read
    while (!body_chunks_.empty()) {
        auto& front_chunk = body_chunks_.front();
        size_t bytes_read = front_chunk.read(buffer, buffer_size);
        
        if (bytes_read > 0) {
            // If the current chunk was read completely, remove it
            if (front_chunk.empty()) {
                body_chunks_.pop_front();
            }
            // Wake waiting writers
            write_cv_.notify_one();
            return static_cast<int>(bytes_read);
        }
        
        // If the chunk is empty, remove it and go to the next one
        body_chunks_.pop_front();
    }
    
    // Connection closed or end of data, return 0
    return 0;
}

int HttpClient::Write(const char* buffer, size_t buffer_size) {
    if (!connected_ || !request_chunked_) {
        ESP_LOGE(TAG, "Cannot write: connection closed or not chunked mode");
        return -1;
    }
    
    if (buffer_size == 0) {
        // Send the final chunk
        std::string end_chunk = "0\r\n\r\n";
        return tcp_->Send(end_chunk);
    }
    
    // Send a chunk
    std::ostringstream chunk;
    chunk << std::hex << buffer_size << "\r\n";
    chunk.write(buffer, buffer_size);
    chunk << "\r\n";
    
    std::string chunk_data = chunk.str();
    return tcp_->Send(chunk_data);
}

int HttpClient::GetStatusCode() {
    if (!headers_received_) {
        // Wait for the headers
        auto bits = xEventGroupWaitBits(event_group_handle_, 
                                        EC801E_HTTP_EVENT_HEADERS_RECEIVED | EC801E_HTTP_EVENT_ERROR,
                                        pdFALSE, pdFALSE, 
                                        pdMS_TO_TICKS(timeout_ms_));
        
        if (bits & EC801E_HTTP_EVENT_ERROR) {
            return -1;
        }
        if (!(bits & EC801E_HTTP_EVENT_HEADERS_RECEIVED)) {
            ESP_LOGE(TAG, "Wait for HTTP headers receive timeout");
            return -1;
        }
    }
    
    return status_code_;
}

std::string HttpClient::GetResponseHeader(const std::string& key) const {
    auto it = response_headers_.find(key);
    if (it != response_headers_.end()) {
        return it->second;
    }
    return "";
}

size_t HttpClient::GetBodyLength() {
    if (!headers_received_) {
        GetStatusCode();  // this waits for the headers
    }
    
    if (response_chunked_) {
        return 0;  // length unknown in chunked mode
    }
    
    return content_length_;
}

void HttpClient::AddBodyData(const std::string& data) {
    if (data.empty()) return;
    
    std::lock_guard<std::mutex> read_lock(read_mutex_);
    body_chunks_.emplace_back(data);  // use the constructor to avoid an extra copy
    cv_.notify_one();  // signal new data
    write_cv_.notify_one();  // signal writers
}

void HttpClient::AddBodyData(std::string&& data) {
    if (data.empty()) return;
    
    std::lock_guard<std::mutex> read_lock(read_mutex_);
    body_chunks_.emplace_back(std::move(data));  // use move semantics to avoid a copy
    cv_.notify_one();  // signal new data
    write_cv_.notify_one();  // signal writers
}

std::string HttpClient::ReadAll() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // Wait until done
    auto timeout = std::chrono::milliseconds(timeout_ms_);
    bool completed = cv_.wait_for(lock, timeout, [this] { 
        return eof_; 
    });
    
    if (!completed) {
        ESP_LOGE(TAG, "Wait for HTTP content receive complete timeout");
    }
    
    // Collect all the data
    std::string result;
    std::lock_guard<std::mutex> read_lock(read_mutex_);
    for (const auto& chunk : body_chunks_) {
        result.append(chunk.data);
    }
    
    return result;
}