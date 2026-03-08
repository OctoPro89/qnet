#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <qnet/qnet.h>
#include <qnet/socket.h>
#include <qnet/network.h>
#include <qnet/endpoint.h>

#define PORT 40000

void run_peer_A() {
    printf("[A] Starting server...\n");

    qnet_ip_endpoint epA = qnet_ip_endpoint_create("127.0.0.1", PORT);

    qnet_socket listenSock = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendall_recvall, // doesn't matter for packets
        qnet_socket_type_tcp
    );

    if (!qnet_socket_bind(listenSock, &epA)) {
        printf("[A] Failed to bind socket!\n");
        return;
    }

    if (!qnet_socket_listen(listenSock, NULL, 8)) {
        printf("[A] Failed to listen!\n");
        return;
    }

    printf("[A] Waiting for connection...\n");

    qnet_socket peer = { 0 };
    qnet_ip_endpoint peer_ep = { 0 };

    while (!qnet_socket_accept(listenSock, &peer, &peer_ep)) {
        Sleep(50);
    }

    printf("[A] Connected from %s:%d\n", peer_ep.ip_str, peer_ep.port);

    // Send a message
    const char* msg = "Hello from Peer A!";
    if (!qnet_socket_send_packet(peer, msg, (int)strlen(msg), NULL)) {
        printf("[A] Failed to send message!\n");
    }
    else {
        printf("[A] Sent: %s\n", msg);
    }

    // Receive a reply
    char buf[256] = { 0 };
    int bytes_received = 0;
    if (!qnet_socket_recv_packet(peer, buf, &bytes_received, NULL)) {
        printf("[A] Failed to receive message!\n");
    }
    else {
        buf[bytes_received] = '\0';
        printf("[A] Received: %s\n", buf);
    }

    qnet_socket_close(peer);
    qnet_socket_close(listenSock);

    system("pause");
}

int main() {
    qnet_initialize();
    run_peer_A();
    qnet_shutdown();
    return 0;
}
