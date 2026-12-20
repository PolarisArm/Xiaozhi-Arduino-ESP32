#ifndef TCP_H
#define TCP_H


#include <string>
#include <functional>

class Tcp {
public:
    virtual ~Tcp() = default;
    virtual bool Connect(const std::string& host, int port) = 0;
    virtual void Disconnect() = 0;
    virtual int Send(const std::string& data) = 0;

    virtual void OnStream(std::function<void(std::string&& data)> callback) {
        stream_callback_ = callback;
    }
    
    virtual void OnDisconnected(std::function<void()> callback) {
        disconnect_callback_ = callback;
    }
    
    // Connection state queries
    bool connected() const { return connected_; }

protected:
    std::function<void(std::string&& data)> stream_callback_;
    std::function<void()> disconnect_callback_;
    
    // Connection state
    bool connected_ = false;         // whether data can be read and written
};

#endif // TCP_H
