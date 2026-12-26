/* host-test stand-in for sceKernelSendNotificationRequest: prints the toast */
#undef access
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int dev, notify_request_t *req, size_t len,
                                     int flags) {
    (void)dev; (void)len; (void)flags;
    printf("TOAST %s\n", req->message);
    fflush(stdout);
    return 0;
}

/* Firmware 14.23: access() says no under /user, where opening the same file works. */
int console_access(const char *path, int how);
int console_access(const char *path, int how) {
    if (strstr(path, "/pictures/") || strstr(path, "/app/PPSA")) {
        errno = EACCES;
        return -1;
    }
    return access(path, how);
}
