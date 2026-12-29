#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <ctype.h>

int main(void)
{
    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "task30.sock");

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        return 1;
    }
    unlink(addr.sun_path);
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        return 1;
    }
    if (listen(fd, 10) == -1) {
        perror("listen");
        unlink(addr.sun_path);
        return 1;
    }

    int client = accept(fd, NULL, NULL);
    if (client == -1) {
        perror("accept");
        unlink(addr.sun_path);
        return 1;
    }

    unsigned char buf[512];
    ssize_t n;
    while ((n = read(client, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++)
            putchar(toupper(buf[i]));
        fflush(stdout);
    }
    if (n < 0) perror("read");
    close(client);
    close(fd);
    unlink(addr.sun_path);
    return n < 0;
}
