#include <qnet/network.h>
#include <qnet/https_client.h>
#include <stdio.h>

int main() {
    qnet_initialize();

    qnet_https_client client;
    qnet_http_response resp;

    if (!qnet_https_client_init(&client, "api.torbox.app", 443, true)) {
        printf("HTTPS init failed\n");
        return 1;
    }

    qnet_https_client_set_auth_header(&client, "Bearer", "819ac73c-c4a3-4466-8525-aa016955c24b");

    if (qnet_https_client_get(&client, "/v1/api/torrents/mylist?offset=0&limit=1000&bypass_cache=false", &resp)) {
        fwrite(resp.body.data, 1, resp.body.length, stdout);
        qnet_http_response_free(&resp);
    }

    qnet_https_client_close(&client);
    qnet_shutdown();
}
