#ifndef HTTP_H
#define HTTP_H

#include <string>
#include <map>
#include <functional>

class Http {
public:
    virtual ~Http() = default;

    // Set timeout
    virtual void SetTimeout(int timeout_ms) = 0;

    // Set an HTTP request header
    virtual void SetHeader(const std::string& key, const std::string& value) = 0;

    // Set the HTTP content
    virtual void SetContent(std::string&& content) = 0;

    // Open the HTTP connection and send the request
    virtual bool Open(const std::string& method, const std::string& url) = 0;

    // Close the HTTP connection
    virtual void Close() = 0;

    // Read HTTP response data
    virtual int Read(char* buffer, size_t buffer_size) = 0;

    // Write HTTP request data
    virtual int Write(const char* buffer, size_t buffer_size) = 0;

    // Get the HTTP response status code
    virtual int GetStatusCode() = 0;

    // Get the HTTP response header with the given key
    virtual std::string GetResponseHeader(const std::string& key) const = 0;

    // Get the HTTP response body length
    virtual size_t GetBodyLength() = 0;

    // Get the HTTP response body
    virtual std::string ReadAll() = 0;
};

#endif // HTTP_H