#include <stdio.h>
#include <string.h>

#include <qnet/network.h>
#include <qnet/socket.h>
#include <qnet/endpoint.h>

#include <qnet/tls.h>

int main() {
    qnet_initialize();

    /* 1. Resolve + connect */
    qnet_ip_endpoint ep = qnet_ip_endpoint_create("youtube.com", 443);

    qnet_socket sock = qnet_socket_create(
        ep.ip_ver,
        qnet_socket_io_type_send_recv,
        qnet_socket_type_tcp
    );

    if (!qnet_socket_connect(sock, &ep)) {
        printf("TCP connect failed\n");
        return 1;
    }

    /* 2. Initialize TLS */
    qnet_tls_socket tls;
    if (!qnet_tls_init(&tls, sock, "youtube.com", 11)) {
        printf("TLS init failed\n");
        return 1;
    }

    if (!qnet_tls_handshake(&tls)) {
        printf("TLS handshake failed\n");
        return 1;
    }

    printf("TLS handshake complete\n");

    /* 3. Send HTTPS request */
    const char* request =
        "GET / HTTP/1.1\r\n"
        "Host: youtube.com\r\n"
        "User-Agent: qnet-test/1.0\r\n"
        "Accept: */*\r\n"
        "Connection: close\r\n"
        "\r\n";

    qnet_tls_send(&tls, request, (int)strlen(request));

    /* 4. Read response */
    char buffer[4096];
    int received;

    while ((received = qnet_tls_recv(&tls, buffer, sizeof(buffer))) > 0) {
        fwrite(buffer, 1, received, stdout);
    }

    qnet_tls_close(&tls);

    /* 5. Cleanup */
    qnet_socket_close(sock);
    qnet_shutdown();

    return 0;
}
