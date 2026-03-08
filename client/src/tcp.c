#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <qnet/qnet.h>
#include <qnet/network.h>
#include <qnet/socket.h>
#include <qnet/endpoint.h>

#define PORT 40000

void run_peer_B() {
    printf("[B] Starting client...\n");

    qnet_ip_endpoint epA = qnet_ip_endpoint_create("127.0.0.1", PORT);

    qnet_socket sock = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendall_recvall, // doesn't matter for packets
        qnet_socket_type_tcp
    );

    // Retry connecting until server is ready
    while (!qnet_socket_connect(sock, &epA)) {
        printf("[B] Server not ready, retrying in 100ms...\n");
        Sleep(100);
    }

    printf("[B] Connected!\n");

    // Receive the message
    char buf[256] = { 0 };
    int bytes_received = 0;
    if (!qnet_socket_recv_packet(sock, buf, &bytes_received, NULL)) {
        printf("[B] Failed to receive message!\n");
    }
    else {
        buf[bytes_received] = '\0';
        printf("[B] Received: %s\n", buf);
    }

    // Send a reply
    const char* reply = "Hello from Peer B!";
    if (!qnet_socket_send_packet(sock, reply, (int)strlen(reply), NULL)) {
        printf("[B] Failed to send message!\n");
    }
    else {
        printf("[B] Sent: %s\n", reply);
    }

    qnet_socket_close(sock);

    system("pause");
}

int main() {
    qnet_initialize();
    run_peer_B();
    qnet_shutdown();
    return 0;
}
