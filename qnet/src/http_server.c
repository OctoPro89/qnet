#include <qnet/http_server.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static void qnet_http_handle_api(qnet_http_server* server, qnet_socket client, const char* method, const char* path) {
    int out = 0;

    // Example GET endpoint
    if (strcmp(path, "/api/mylist") == 0 && strcmp(method, "GET") == 0) {
        // TODO: make a server-side request to Torbox API
        const char* proxy_response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Access-Control-Allow-Origin: *\r\n"
            "Connection: close\r\n"
            "\r\n"
            "{\"success\":true,\"data\":[]}";

        qnet_socket_send(client, proxy_response, strlen(proxy_response), &out, NULL);
        return;
    }

    // Example POST endpoint
    if (strcmp(path, "/api/submit") == 0 && strcmp(method, "POST") == 0) {
        // Here you can read body from socket and respond
        char buf[4096];
        int received = 0;
        if (qnet_socket_recv(client, buf, sizeof(buf) - 1, &received, NULL)) {
            buf[received] = 0;
            printf("[http] POST body: %s\n", buf);
        }

        const char* resp =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Access-Control-Allow-Origin: *\r\n"
            "Connection: close\r\n"
            "\r\n"
            "{\"success\":true}";

        qnet_socket_send(client, resp, strlen(resp), &out, NULL);
        return;
    }

    // fallback 404
    const char* resp404 =
        "HTTP/1.1 404 Not Found\r\n"
        "Content-Length:0\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "\r\n";

    qnet_socket_send(client, resp404, strlen(resp404), &out, NULL);
}

static const char* qnet_http_mime(const char* path) {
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

static void qnet_http_send_file(qnet_socket sock, const char* path) {
    FILE* f = fopen(path, "rb");

    if (!f) {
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
        "Access-Control-Allow-Origin: *\r\n"
        "Connection: close\r\n"
        "\r\n",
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

static void qnet_http_handle_connection(qnet_http_server* server, qnet_socket client) {
    char buf[4096];
    int received = 0;

    while (received == 0) {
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
    char plain_path[1024];
    char* query = NULL;

    sscanf(buf, "%7s %1023s", method, path);

    strcpy(plain_path, path);

    char* q = strchr(plain_path, '?');
    if (q) {
        *q = '\0'; // terminate path
        query = q + 1; // start of query parameters
    }

    for (int i = 0; i < server->route_count; i++) {
        if (strcmp(plain_path, server->routes[i].path) == 0) {
            char body[4096] = { 0 };
            if (strcmp(method, "POST") == 0) {
                // TODO: read body from socket
            }
            server->routes[i].callback(client, method, query, body);
            return;
        }
    }

    // fallback to static file
    char file_path[1024];
    if (!strcmp(path, "/")) {
        sprintf(file_path, "%s/index.html", server->root);
    }
    else {
        sprintf(file_path, "%s%s", server->root, path);
    }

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

void qnet_http_server_poll(qnet_http_server* server) {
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

void qnet_http_server_shutdown(qnet_http_server* server) {
    qnet_socket_close(server->listen_socket);
}

b8 qnet_http_register_route(qnet_http_server* server, const char* path, qnet_http_route_callback callback) {
    if (server->route_count >= QNET_MAX_ROUTES) return false;
    server->routes[server->route_count].path = path;
    server->routes[server->route_count].callback = callback;
    server->route_count++;
    return true;
}

b8 qnet_http_get_param(const char* query, const char* key, char* out, int max){
    if (!query) return false;

    const char* p = query;

    while (*p) {

        const char* eq = strchr(p, '=');
        if (!eq) break;

        u64 key_len = eq - p;

        if (strncmp(p, key, key_len) == 0 && strlen(key) == key_len) {

            const char* val = eq + 1;
            const char* end = strchr(val, '&');

            u64 len = end ? (end - val) : strlen(val);
            if (len >= max) len = max - 1;

            memcpy(out, val, len);
            out[len] = 0;

            return true;
        }

        p = strchr(p, '&');
        if (!p) break;
        p++;
    }

    return false;
}