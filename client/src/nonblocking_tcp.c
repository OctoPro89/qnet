#include <stdio.h>
#include <string.h>
#include <qnet/qnet.h>
#include <qnet/network.h>
#include <qnet/endpoint.h>
#include <qnet/error.h>
#include <qnet/socket.h>
#include <qnet/netdefs.h>
#include <stdlib.h>

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>

#define PORT 40000

void run_peer_B() {
    printf("[B] Starting...\n");

    qnet_ip_endpoint epA = qnet_ip_endpoint_create("127.0.0.1", PORT);

    qnet_socket sock = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendall_recvall,
        qnet_socket_type_tcp
    );

    qnet_socket_set_option(sock, qnet_socket_option_nonblocking, 1);

    printf("[B] Connecting...\n");
    qnet_socket_connect(sock, &epA);

    /* -------- wait for connect -------- */
    while (1) {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &sock,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_write,
            &revents
        );

        if (revents & qnet_socket_poll_events_write) {
            printf("[B] Connected!\n");
            break;
        }
    }

    /* -------- receive hello -------- */
    char buf[256] = { 0 };
    int received = 0;

    while (received == 0) {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &sock,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_read,
            &revents
        );

        if (revents & qnet_socket_poll_events_read) {
            qnet_socket_recv(sock, buf, sizeof(buf) - 1, &received, NULL);
        }
    }

    printf("[B] Received: %s\n", buf);

    /* -------- send reply -------- */
    const char* reply = "Hello from Peer B!";
    int sent = 0;

    while (sent == 0) {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &sock,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_write,
            &revents
        );

        if (revents & qnet_socket_poll_events_write) {
            qnet_socket_send(sock, reply, (int)strlen(reply), &sent, NULL);
        }
    }

    qnet_socket_close(sock);

    system("pause");
}

int main(int argc, char** argv) {
    qnet_initialize();

    run_peer_B();
    
    qnet_shutdown();
    return 0;
}
