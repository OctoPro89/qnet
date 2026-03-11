#pragma once

#include <qnet/qnet.h>
#include <qnet/socket.h>
#include <qnet/endpoint.h>

typedef struct
{
    qnet_socket listen_socket;
    qnet_ip_endpoint endpoint;

    char root[512];
} qnet_http_server;

QNETAPI b8 qnet_http_server_init(qnet_http_server* server, const char* ip, u16 port, const char* public_dir);
QNETAPI void qnet_http_server_poll(qnet_http_server* server);
QNETAPI void qnet_http_server_shutdown(qnet_http_server* server);