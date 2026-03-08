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

void run_peer_A() {
    printf("[A] Starting...\n");

    qnet_ip_endpoint epA = qnet_ip_endpoint_create("127.0.0.1", PORT);

    qnet_socket listenSock = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendall_recvall,
        qnet_socket_type_tcp
    );

    qnet_socket_set_option(listenSock, qnet_socket_option_nonblocking, 1);
    qnet_socket_bind(listenSock, &epA);
    qnet_socket_listen(listenSock, NULL, 8);

    printf("[A] Waiting for connection...\n");

    qnet_socket peer = { 0 };
    qnet_ip_endpoint peer_ep = { 0 };

    /* -------- accept loop -------- */
    while (1) {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &listenSock,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_read,
            &revents
        );

        if (revents & qnet_socket_poll_events_read) {
            if (qnet_socket_accept(listenSock, &peer, &peer_ep)) {
                printf("[A] Connected from %s:%d\n",
                    peer_ep.ip_str, peer_ep.port);
                break;
            }
        }
    }

    /* -------- send hello -------- */
    const char* msg = "Hello from Peer A!";
    int sent = 0;

    while (sent == 0) {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &peer,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_write,
            &revents
        );

        if (revents & qnet_socket_poll_events_write) {
            qnet_socket_send(peer, msg, (int)strlen(msg), &sent, NULL);
        }
    }

    /* -------- receive reply -------- */
    char buf[256] = { 0 };
    int received = 0;

    while (received == 0) {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &peer,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_read,
            &revents
        );

        if (revents & qnet_socket_poll_events_read) {
            qnet_socket_recv(peer, buf, sizeof(buf) - 1, &received, NULL);
        }
    }

    printf("[A] Received: %s\n", buf);

    qnet_socket_close(peer);
    qnet_socket_close(listenSock);

    system("pause");
}


int main(int argc, char** argv) {
    qnet_initialize();

    run_peer_A();

    qnet_shutdown();
    return 0;
}
