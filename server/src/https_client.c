#include <qnet/network.h>
#include <qnet/https_client.h>
#include <stdio.h>

int main() {
    qnet_initialize();

    qnet_https_client client;
    qnet_http_buffer resp;

    if (!qnet_https_client_init(&client, "youtube.com", 443)) {
        printf("HTTPS init failed\n");
        return 1;
    }

    qnet_https_client_set_header(&client, "Accept-Language", "en-US");

    if (qnet_https_client_get(&client, "/", &resp)) {
        fwrite(resp.data, 1, resp.length, stdout);
        qnet_http_buffer_free(&resp);
    }

    qnet_https_client_close(&client);
    qnet_shutdown();
}
