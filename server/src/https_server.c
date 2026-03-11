#include <qnet/network.h>
#include <qnet/http_server.h>

int main()
{
    qnet_initialize();

    qnet_http_server server;

    qnet_http_server_init(
        &server,
        "0.0.0.0",
        40000,
        "public"
    );

    while (1)
    {
        qnet_http_server_poll(&server);
    }

    qnet_http_server_shutdown(&server);

    qnet_shutdown();
}