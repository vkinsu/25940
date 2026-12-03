
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>

#define ASYNC_PATH "task32_a.sock"
#define SYNC_PATH  "task32_s.sock"

int main(int argc, char *argv[]) {
    if (argc < 7 || argc > 8 ||
        (strcmp(argv[1], "async") && strcmp(argv[1], "sync"))) {
        printf("Usage: %s async|sync char len min_ms max_ms count [seed]\n",
               argv[0]);
        return 1;
    }

    const char *path = !strcmp(argv[1], "async")
                       ? ASYNC_PATH : SYNC_PATH;

    char ch = argv[2][0];
    int len = atoi(argv[3]);
    int lo = atoi(argv[4]);
    int hi = atoi(argv[5]);
    int count = atoi(argv[6]);

    if (strlen(argv[2]) != 1 ||
        len < 1 || len > 1000 ||
        lo < 0 || hi < lo || hi > 60000 ||
        count < 1)
        return 1;

    srand(argc == 8 ? (unsigned)strtoul(argv[7], NULL, 10)
                    : (unsigned)time(NULL) ^ getpid());

    signal(SIGPIPE, SIG_IGN);

    // Создаём сокет
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    // Подключаемся к серверу
    if (connect(fd, (struct sockaddr *)&addr,
                sizeof(addr)) == -1) {
        perror("connect");
        close(fd);
        return 1;
    }

    char buf[1024];

    // Отправляем сообщения с заданной периодичностью
    for (int i = 0; i < count; i++) {
        int ms = lo + rand() % (hi - lo + 1);

        struct timespec delay = {
            ms / 1000,
            (ms % 1000) * 1000000L
        };

        while (nanosleep(&delay, &delay) == -1 &&
               errno == EINTR);

        // Формируем сообщение
        for (int j = 0; j < len; j++)
            buf[j] = ch == '*' ? 'a' + rand() % 26 : ch;

        buf[len] = '\n';

        // Отправляем все символы
        int sent = 0;

        while (sent < len + 1) {
            ssize_t n = write(fd, buf + sent, len + 1 - sent);

            if (n < 0 && errno == EINTR)
                continue;

            if (n <= 0) {
                perror("write");
                close(fd);
                return 1;
            }

            sent += n;
        }
    }

    close(fd);
    return 0;
}