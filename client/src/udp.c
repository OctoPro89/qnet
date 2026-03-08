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
    qnet_socket client = qnet_socket_create(
        qnet_ip_ver_ipv4,
        qnet_socket_io_type_sendto_recvfrom,
        qnet_socket_type_udp
    );

    // Destination server endpoint
    qnet_ip_endpoint server_ep =
        qnet_ip_endpoint_create("127.0.0.1", 7777);

    const char* msg = "Hello from UDP client!";
    i32 sent = 0;

    if (qnet_socket_send(
        client,
        msg,
        (i32)strlen(msg),
        &sent,
        &server_ep
    )) {
        printf("Sent %d bytes to server\n", sent);
    }
    else {
        printf("Failed to send UDP packet\n");
    }

    qnet_socket_close(client);
    qnet_shutdown();
    return 0;
}
