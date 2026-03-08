#include <stdio.h>
#include <string.h>

#include <qnet/network.h>
#include <qnet/socket.h>
#include <qnet/endpoint.h>

int main(void) {
    if (!qnet_initialize()) {
        printf("qnet init failed\n");
        return 1;
    }

    // Create UDP socket
    qnet_socket server = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendto_recvfrom,
        qnet_socket_type_udp
    );

    // Make socket non-blocking
    qnet_socket_set_option(
        server,
        qnet_socket_option_nonblocking,
        1
    );

    // Bind to all interfaces on port 7777
    qnet_ip_endpoint bind_ep =
        qnet_ip_endpoint_create("0.0.0.0", 7777);

    if (!qnet_socket_bind(server, &bind_ep)) {
        printf("Failed to bind UDP socket\n");
        return 1;
    }

    printf("Poll-based UDP server running on port 7777...\n");

    char buffer[1024];

    while (1) {
        qnet_socket_poll_events events = 0;

        // Poll for incoming data (1ms timeout)
        i32 ready = qnet_socket_poll(
            &server,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_in,
            &events
        );

        if (ready < 0) {
            printf("Poll error\n");
            break;
        }

        if (ready == 0) {
            // Timeout – do other game/server work here
            continue;
        }

        // Data available
        if (events & qnet_socket_poll_events_read) {
            qnet_ip_endpoint from = { 0 };
            i32 received = 0;

            if (qnet_socket_recv(
                server,
                buffer,
                sizeof(buffer) - 1,
                &received,
                &from
            )) {
                buffer[received] = '\0';

                printf(
                    "Recv %d bytes from %s:%d -> \"%s\"\n",
                    received,
                    from.ip_str,
                    from.port,
                    buffer
                );

                // Echo back
                i32 sent = 0;
                qnet_socket_send(
                    server,
                    buffer,
                    received,
                    &sent,
                    &from
                );
            }
        }

        // Optional error handling
        if (events & qnet_socket_poll_events_err) {
            printf("Socket error detected\n");
            break;
        }
    }

    qnet_socket_close(server);
    qnet_shutdown();
    return 0;
}
