#include <qnet/https_client.h>
#include <qnet/network.h>
#include <qnet/qjson.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>

#define FILE_NAME_MAX       512
#define FILE_SHORT_NAME_MAX 256
#define FILE_ABS_PATH_MAX   512
#define FILE_S3_PATH_MAX    512
#define FILE_MD5_MAX        512
#define FILE_MIME_MAX       512

typedef struct {
    i32  id;
    char hash[65];
    char name[FILE_NAME_MAX];
    char absolute_path[FILE_ABS_PATH_MAX];
    char s3_path[FILE_S3_PATH_MAX];
    char short_name[FILE_SHORT_NAME_MAX];
    i64  size;
    char mimetype[FILE_MIME_MAX];
    b8   zipped;
    b8   infected;
    b8   md5_present;
    char md5[FILE_MD5_MAX];
} file_item;

typedef struct {
    i32  id;
    char auth_id[37];
    i32  server;
    char hash[65];
    char name[1024];
    char magnet[1024];
    i64  size;
    b8   active;
    b8   allow_zipped;
    b8   cached;
    char cached_at[32];
    b8   download_finished;
    b8   download_present;
    char download_path[512];
    i64  download_speed;
    char download_state[64];
    b8   torrent_file;
    float progress;

    file_item* files;
    size_t    file_count;
} torrent_item;

typedef struct {
    b8 success_present;
    b8 success;

    b8 error_present;
    char error[128];

    b8 detail_present;
    char detail[256];

    torrent_item* data;
    size_t        data_count;
} get_my_list_response;

typedef struct {
    b8 success_present;
    b8 success;

    b8 error_present;
    char error[128];

    b8 detail_present;
    char detail[256];

    b8 data_present;
    char data[1024];
} request_dl_response;

static const qjson_field request_dl_fields[] = {
    QJSON_FIELD_NULLABLE_BOOL(success, request_dl_response),
    QJSON_FIELD_NULLABLE_STRING(error, request_dl_response, 128),
    QJSON_FIELD_NULLABLE_STRING(detail, request_dl_response, 256),
    QJSON_FIELD_NULLABLE_STRING(data, request_dl_response, 1024),
};

static const qjson_field file_item_fields[] = {
    { "id", QJSON_TYPE_I32, 0,
      offsetof(file_item, id), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "hash", QJSON_TYPE_STRING, 0,
      offsetof(file_item, hash), 0,
      NULL, 0, 0, 65, 0, 0, 0, 0 },

    { "name", QJSON_TYPE_STRING, 0,
      offsetof(file_item, name), 0,
      NULL, 0, 0, FILE_NAME_MAX, 0, 0, 0, 0 },

    { "absolute_path", QJSON_TYPE_STRING, 0,
      offsetof(file_item, absolute_path), 0,
      NULL, 0, 0, FILE_ABS_PATH_MAX, 0, 0, 0, 0 },

    { "s3_path", QJSON_TYPE_STRING, 0,
      offsetof(file_item, s3_path), 0,
      NULL, 0, 0, FILE_S3_PATH_MAX, 0, 0, 0, 0 },

    { "short_name", QJSON_TYPE_STRING, 0,
      offsetof(file_item, short_name), 0,
      NULL, 0, 0, FILE_SHORT_NAME_MAX, 0, 0, 0, 0 },

    { "size", QJSON_TYPE_I64, 0,
      offsetof(file_item, size), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "mimetype", QJSON_TYPE_STRING, 0,
      offsetof(file_item, mimetype), 0,
      NULL, 0, 0, FILE_MIME_MAX, 0, 0, 0, 0 },

    { "zipped", QJSON_TYPE_BOOL, 0,
      offsetof(file_item, zipped), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "infected", QJSON_TYPE_BOOL, 0,
      offsetof(file_item, infected), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "md5", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(file_item, md5), offsetof(file_item, md5_present),
      NULL, 0, 0, FILE_MD5_MAX, 0, 0, 0, 0 },
};

static const qjson_field torrent_item_fields[] = {

    { "id", QJSON_TYPE_I32, 0,
      offsetof(torrent_item, id), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "auth_id", QJSON_TYPE_STRING, 0,
      offsetof(torrent_item, auth_id), 0,
      NULL, 0, 0, 37, 0, 0, 0, 0 },

    { "server", QJSON_TYPE_I32, 0,
      offsetof(torrent_item, server), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "hash", QJSON_TYPE_STRING, 0,
      offsetof(torrent_item, hash), 0,
      NULL, 0, 0, 65, 0, 0, 0, 0 },

    { "name", QJSON_TYPE_STRING, 0,
      offsetof(torrent_item, name), 0,
      NULL, 0, 0, 1024, 0, 0, 0, 0 },

    { "magnet", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(torrent_item, magnet), 0,
      NULL, 0, 0, 1024, 0, 0, 0, 0 },

    { "size", QJSON_TYPE_I64, 0,
      offsetof(torrent_item, size), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "active", QJSON_TYPE_BOOL, 0,
      offsetof(torrent_item, active), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "allow_zipped", QJSON_TYPE_BOOL, 0,
      offsetof(torrent_item, allow_zipped), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "cached", QJSON_TYPE_BOOL, 0,
      offsetof(torrent_item, cached), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "cached_at", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(torrent_item, cached_at), 0,
      NULL, 0, 0, 32, 0, 0, 0, 0 },

    { "download_finished", QJSON_TYPE_BOOL, 0,
      offsetof(torrent_item, download_finished), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "download_present", QJSON_TYPE_BOOL, 0,
      offsetof(torrent_item, download_present), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "download_path", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(torrent_item, download_path), 0,
      NULL, 0, 0, 512, 0, 0, 0, 0 },

    { "download_speed", QJSON_TYPE_I64, 0,
      offsetof(torrent_item, download_speed), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "download_state", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(torrent_item, download_state), 0,
      NULL, 0, 0, 64, 0, 0, 0, 0 },

    { "torrent_file", QJSON_TYPE_BOOL, 0,
      offsetof(torrent_item, torrent_file), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "progress", QJSON_TYPE_F32, 0,
      offsetof(torrent_item, progress), 0,
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    {
        "files",
        QJSON_TYPE_ARRAY,
        QJSON_F_NULLABLE,
        offsetof(torrent_item, files),
        0, /* present_offset */
        file_item_fields,
        sizeof(file_item_fields) / sizeof(file_item_fields[0]),
        sizeof(file_item),
        0,
        QJSON_TYPE_STRUCT,
        sizeof(file_item),
        1024,
        offsetof(torrent_item, file_count)
    }
};

static const qjson_field get_my_list_response_fields[] = {
    { "success", QJSON_TYPE_BOOL, 0,
      offsetof(get_my_list_response, success),
      offsetof(get_my_list_response, success_present),
      NULL, 0, 0, 0, 0, 0, 0, 0 },

    { "error", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(get_my_list_response, error),
      offsetof(get_my_list_response, error_present),
      NULL, 0, 0, 128, 0, 0, 0, 0 },

    { "detail", QJSON_TYPE_STRING, QJSON_F_NULLABLE,
      offsetof(get_my_list_response, detail),
      offsetof(get_my_list_response, detail_present),
      NULL, 0, 0, 256, 0, 0, 0, 0 },

//{
//    "data",
//    QJSON_TYPE_ARRAY,
//    0,
//    offsetof(get_my_list_response, data),
//    0,
//    torrent_item_fields,
//    sizeof(torrent_item_fields) / sizeof(torrent_item_fields[0]),
//    sizeof(torrent_item),
//    0,
//    QJSON_TYPE_STRUCT,
//    sizeof(torrent_item),   // array_elem_size
//    1024,                    // array_max_count
//    offsetof(get_my_list_response, data_count)
//}
    QJSON_FIELD_STRUCT_ARRAY(data, 0, get_my_list_response, torrent_item, torrent_item_fields, 1024, data_count)
};

get_my_list_response* get_my_list(qnet_https_client* client, qnet_http_response* resp) {
    if (qnet_https_client_get(client, "/v1/api/torrents/mylist?offset=0&limit=1000&bypass_cache=false", resp, true)) {
        char* json_string = resp->body.data;
        json_string[resp->body.length] = '\0';

        get_my_list_response* tresp = calloc(1, sizeof(get_my_list_response));

        qjson_error err = { 0 };
        qjson_result res = qjson_deserialize(tresp, get_my_list_response_fields, _countof(get_my_list_response_fields), json_string, &err);

        return tresp;
    }

    return NULL;
}

void get_my_list_cleanup(get_my_list_response* tresp, qnet_http_response* resp) {
    if (!tresp) goto end;

    printf("data_count = %zu\n", tresp->data_count);
    for (size_t i = 0; i < tresp->data_count; i++) {
        torrent_item* t = &tresp->data[i];
        if (t->files) free(t->files);
    }

    if (tresp->data) free(tresp->data);
    free(tresp);

end:
    if (resp) {
        qnet_http_response_free(resp);
    }
}

request_dl_response* request_dl_link(qnet_https_client* client, qnet_http_response* resp, i32 torrent_id, i32 file_id) {
    char path[1024];
    snprintf(path, 1024, "/v1/api/torrents/requestdl?token=APIKEY&torrent_id=%d&file_id=%d&zip_link=false&torrent_file=false&user_ip=&redirect=false", torrent_id, file_id);
    if (qnet_https_client_get(client, path, resp, true)) {
        char* json_string = resp->body.data;
        json_string[resp->body.length] = '\0';

        request_dl_response* tresp = calloc(1, sizeof(request_dl_response));

        qjson_error err = { 0 };
        qjson_result res = qjson_deserialize(tresp, request_dl_fields, _countof(request_dl_fields), json_string, &err);

        return tresp;
    }

    return NULL;
}

void request_dl_link_cleanup(request_dl_response* tresp, qnet_http_response* resp) {
    if (tresp) {
        free(tresp);
    }

    if (resp) {
        qnet_http_response_free(resp);
    }
}

int main() {
    qnet_initialize();

    qnet_https_client client;

    if (!qnet_https_client_init(&client, "api.torbox.app", 443, true)) {
        printf("HTTPS init failed\n");
        return 1;
    }

    qnet_https_client_set_auth_header(&client, "Bearer", "APIKEY");

    get_my_list_response* mylist = NULL;
    i32 id = -1;
    i32 file_id = -1;

    qnet_http_response resp = { 0 };
    mylist = get_my_list(&client, &resp);

    id = mylist->data[1].id;
    file_id = mylist->data[1].files[0].id;

    get_my_list_cleanup(mylist, &resp);

    request_dl_response* dl = NULL;
    {
        qnet_http_response resp = { 0 };
        dl = request_dl_link(&client, &resp, id, file_id);
        printf("%s\n", dl->data);
        request_dl_link_cleanup(dl, &resp);
    }

    qnet_https_client_close(&client);

    qnet_shutdown();

    _CrtDumpMemoryLeaks();
}
