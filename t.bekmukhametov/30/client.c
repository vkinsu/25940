#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>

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
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        return 1;
    }

    char line[512];
    while (fgets(line, sizeof(line), stdin)) {
        size_t sent = 0, len = strlen(line);
        while (sent < len) {
            ssize_t n = write(fd, line + sent, len - sent);
            if (n <= 0) {
                perror("write");
                return 1;
            }
            sent += n;
        }
    }
    close(fd);
    return 0;
}
