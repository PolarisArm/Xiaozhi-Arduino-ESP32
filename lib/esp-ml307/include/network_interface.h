#ifndef NETWORK_INTERFACE_H
#define NETWORK_INTERFACE_H

#include "http.h"
#include "tcp.h"
#include "udp.h"
#include "mqtt.h"
#include "web_socket.h"

class XiaozhiNetworkInterface {
public:
    virtual ~XiaozhiNetworkInterface() = default;

    // Connection factory interface (pure virtual, implemented by subclasses)
    virtual Http* CreateHttp(int connect_id) = 0;
    virtual Tcp* CreateTcp(int connect_id) = 0;
    virtual Tcp* CreateSsl(int connect_id) = 0;
    virtual Udp* CreateUdp(int connect_id) = 0;
    virtual Mqtt* CreateMqtt(int connect_id) = 0;
    virtual WebSocket* CreateWebSocket(int connect_id) = 0;
};

#endif // NETWORK_INTERFACE_H