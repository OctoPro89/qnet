#include <qnet/http_server.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static const char* qnet_http_mime(const char* path)
{
    const char* ext = strrchr(path, '.');

    if (!ext) return "text/plain";

    if (!strcmp(ext, ".html")) return "text/html";
    if (!strcmp(ext, ".css")) return "text/css";
    if (!strcmp(ext, ".js")) return "application/javascript";
    if (!strcmp(ext, ".json")) return "application/json";
    if (!strcmp(ext, ".png")) return "image/png";
    if (!strcmp(ext, ".jpg")) return "image/jpeg";
    if (!strcmp(ext, ".svg")) return "image/svg+xml";

    return "application/octet-stream";
}

static void qnet_http_send_file(qnet_socket sock, const char* path)
{
    FILE* f = fopen(path, "rb");

    if (!f)
    {
        const char* resp =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Length:0\r\n\r\n";

        i32 out = 0;
        qnet_socket_send(sock, resp, (i32)strlen(resp), &out, NULL);
        return;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char header[512];

    int len = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: %ld\r\n"
        "Content-Type: %s\r\n"
        "Access-Control-Allow-Origin: *"
        "Connection: close\r\n\r\n",
        size,
        qnet_http_mime(path)
    );

    i32 out = 0;
    qnet_socket_send(sock, header, len, &out, NULL);

    char buf[4096];
    size_t r = 0;

    while ((r = fread(buf, 1, sizeof(buf), f)) > 0)
    {
        qnet_socket_send(sock, buf, (i32)r, &out, NULL);
    }

    fclose(f);
}

static void qnet_http_handle_connection(
    qnet_http_server* server,
    qnet_socket client
)
{
    char buf[4096];
    int received = 0;

    while (received == 0)
    {
        qnet_socket_poll_events revents = 0;

        qnet_socket_poll(
            &client,
            1,
            qnet_socket_poll_timeout_wait_1ms,
            qnet_socket_poll_events_read,
            &revents
        );

        if (revents & qnet_socket_poll_events_read)
        {
            if (!qnet_socket_recv(client, buf, sizeof(buf) - 1, &received, NULL))
                return;
        }
    }

    buf[received] = 0;

    printf("[http] request:\n%s\n", buf);

    char method[8];
    char path[1024];

    sscanf(buf, "%7s %1023s", method, path);

    char file_path[1024];

    if (!strcmp(path, "/"))
        sprintf(file_path, "%s/index.html", server->root);
    else
        sprintf(file_path, "%s%s", server->root, path);

    qnet_http_send_file(client, file_path);
}

b8 qnet_http_server_init(qnet_http_server* server, const char* ip, u16 port, const char* public_dir) {

    memset(server, 0, sizeof(*server));

    server->endpoint = qnet_ip_endpoint_create(ip, port);

    strncpy(server->root, public_dir, sizeof(server->root) - 1);

    server->listen_socket = qnet_socket_create(qnet_ip_ver_ipv4, qnet_socket_io_type_send_recv, qnet_socket_type_tcp);

    qnet_socket_set_option(server->listen_socket, qnet_socket_option_nonblocking, 1);

    if (!qnet_socket_bind(server->listen_socket, &server->endpoint)) { return false; }
    if (!qnet_socket_listen(server->listen_socket, NULL, 32)) { return false; }

    return true;
}

void qnet_http_server_poll(qnet_http_server* server)
{
    qnet_socket_poll_events revents = 0;

    qnet_socket_poll(
        &server->listen_socket,
        1,
        qnet_socket_poll_timeout_wait_1ms,
        qnet_socket_poll_events_read,
        &revents
    );

    if (!(revents & qnet_socket_poll_events_read)) { return; }

    qnet_socket client;
    qnet_ip_endpoint client_ep;

    if (!qnet_socket_accept(server->listen_socket, &client, &client_ep)) { return; }

    printf("[http] connection from %s:%d\n",
        client_ep.ip_str,
        client_ep.port);

    qnet_http_handle_connection(server, client);

    qnet_socket_close(client);
}

void qnet_http_server_shutdown(qnet_http_server* server)
{
    qnet_socket_close(server->listen_socket);
}