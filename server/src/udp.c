#include <stdio.h>
#include <string.h>

#include <qnet/network.h>
#include <qnet/socket.h>
#include <qnet/endpoint.h>

int main(void) {
    if (!qnet_initialize()) {
        printf("Failed to initialize qnet\n");
        return 1;
    }

    // Create UDP socket
    qnet_socket server = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendto_recvfrom,
        qnet_socket_type_udp
    );

    // Bind to 0.0.0.0:7777
    qnet_ip_endpoint bind_ep = qnet_ip_endpoint_create("0.0.0.0", 7777);
    if (!qnet_socket_bind(server, &bind_ep)) {
        printf("Failed to bind UDP server\n");
        return 1;
    }

    printf("UDP server listening on port 7777...\n");

    char buffer[1024];

    while (1) {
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
                "Received %d bytes from %s:%d -> \"%s\"\n",
                received,
                from.ip_str,
                from.port,
                buffer
            );
        }
    }

    qnet_socket_close(server);
    qnet_shutdown();
    return 0;
}