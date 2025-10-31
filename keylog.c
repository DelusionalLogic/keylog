#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

typedef struct ssl_st SSL;
typedef struct ssl_ctx_st SSL_CTX;

typedef void (*SSL_CTX_keylog_cb_func)(const SSL *, const char *);

static SSL *(*real_SSL_new)(SSL_CTX *) = NULL;
static void (*SSL_CTX_set_keylog_callback)(SSL_CTX*, SSL_CTX_keylog_cb_func) = NULL;

static struct {
    int f;
} keylog_data;

void init() {
    char *filename = getenv("SSLKEYLOGFILE");
    if(filename == NULL) return;

    keylog_data.f = open(filename, O_WRONLY | O_APPEND | O_CREAT, 0644);
    if(keylog_data.f < 0) return;

    SSL_CTX_set_keylog_callback = dlsym(RTLD_NEXT, "SSL_CTX_set_keylog_callback");
}

static void keylog_cb(const SSL *ssl, const char *line) {
    write(keylog_data.f, line, strlen(line));
    write(keylog_data.f, "\n", 1);
    fsync(keylog_data.f);
}

extern SSL *SSL_new(SSL_CTX *ctx) {
    if(real_SSL_new == NULL) {
        real_SSL_new = dlsym(RTLD_NEXT, __func__);
        assert(real_SSL_new != NULL);

        init();
    }

    if(SSL_CTX_set_keylog_callback != NULL) {
        SSL_CTX_set_keylog_callback(ctx, keylog_cb);
    }

    return real_SSL_new(ctx);
}
