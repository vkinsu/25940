#define __EXTENSIONS__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/ioctl.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/filio.h>

#ifndef SIGIO
#define SIGIO SIGPOLL
#endif

#define MAXC 64
#define LINE 1024

#define ASYNC_PATH "task32_a.sock"
#define SYNC_PATH  "task32_s.sock"

typedef struct {
    int fd;
    char line[LINE];
    int len;
    double prev;
} Client;

Client clients[MAXC];

volatile sig_atomic_t ready = 0;
sigset_t mask;

int server_fd, async, bench;
int connected = 0, finished = 0;
int expected = 2;
long messages = 0, signals = 0, bytes = 0;
double start, first, last;

// Получаем текущее время
double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

// Обработчик сигнала
void on_io(int sig) {
    (void)sig;
    ready = 1;
}

// Включаем неблокирующий режим и асинхронные уведомления
int arm(int fd) {
    int on = 1;
    int flags = fcntl(fd, F_GETFL, 0);

    if (flags == -1 ||
        fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
        return -1;

    if (fcntl(fd, F_SETOWN, getpid()) == -1)
    return -1;

    if (ioctl(fd, FIOASYNC, &on) == -1)
        return -1;

    if (ioctl(fd, I_SETSIG,
            S_INPUT | S_MSG | S_HANGUP | S_ERROR) == -1)
        return -1;

    return 0;
}

// Обрабатываем полученный текст
void process(Client *c, char *buf, ssize_t n) {
    bytes += n;

    for (ssize_t i = 0; i < n; i++) {
        unsigned char ch = buf[i];

        if (ch == '\n') {
            c->line[c->len] = '\0';

            double t = now() - start;
            double gap = c->prev < 0 ? 0 : t - c->prev;

            if (messages == 0)
                first = t;

            last = t;
            messages++;

            if (!bench)
                printf("[%s] t=%6.3fs fd=%d gap=%4.0fms | %s\n",
                       async ? "ASYNC" : "SYNC ",
                       t, c->fd, gap * 1000, c->line);

            c->prev = t;
            c->len = 0;
        }
        else if (c->len < LINE - 1) {
            c->line[c->len++] = (char)toupper(ch);
        }
    }
}

// Асинхронный режим: обслуживаем всех клиентов
int run_async(void) {
    char buf[4096];

    if (arm(server_fd) == -1) {
        perror("arm server");
        return 1;
    }

    while (finished < expected) {
        // Принимаем все новые подключения
        while (connected < expected) {
            int fd = accept(server_fd, NULL, NULL);

            if (fd < 0) {
                if (errno == EINTR)
                    continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    break;
                perror("accept");
                return 1;
            }

            int i;
            for (i = 0; i < MAXC; i++)
                if (clients[i].fd == -1)
                    break;

            if (arm(fd) == -1) {
                perror("arm client");
                close(fd);
                return 1;
            }

            clients[i] = (Client){.fd = fd, .prev = -1};
            connected++;

            if (!bench)
                printf("[ASYNC] t=%.3fs Client fd=%d connected\n",
                       now() - start, fd);
        }

        // Получаем данные от всех подключённых клиентов
        int busy = 0;

        for (int i = 0; i < MAXC; i++) {
            Client *c = &clients[i];

            if (c->fd == -1)
                continue;

            for (int j = 0; j < 32; j++) {
                ssize_t n = read(c->fd, buf, sizeof(buf));

                if (n > 0) {
                    process(c, buf, n);
                    if (j == 31)
                        busy = 1;
                }
                else if (n < 0 && errno == EINTR) {
                    continue;
                }
                else if (n < 0 && (errno == EAGAIN ||
                                   errno == EWOULDBLOCK)) {
                    break;
                }
                else {
                    if (n < 0)
                        perror("read");

                    close(c->fd);
                    c->fd = -1;
                    finished++;
                    break;
                }
            }
        }

        // Засыпаем до получения SIGIO
        if (finished < expected && !busy) {
            while (!ready)
                sigsuspend(&mask);

            ready = 0;
            signals++;
        }
    }

    return 0;
}

// Синхронный режим: обслуживаем клиентов по очереди
int run_sync(void) {
    char buf[4096];

    while (finished < expected) {
        int fd = accept(server_fd, NULL, NULL);

        if (fd == -1) {
            if (errno == EINTR)
                continue;
            perror("accept");
            return 1;
        }

        connected++;

        if (!bench)
            printf("[SYNC ] t=%.3fs Client fd=%d connected\n",
                   now() - start, fd);

        Client c = {.fd = fd, .prev = -1};

        // Пока этот клиент не отключится,
        // следующий клиент не обслуживается
        while (1) {
            ssize_t n = read(fd, buf, sizeof(buf));

            if (n < 0 && errno == EINTR)
                continue;
            if (n <= 0) {
                if (n < 0)
                    perror("read");
                break;
            }

            process(&c, buf, n);
        }

        close(fd);
        finished++;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2 ||
        (strcmp(argv[1], "async") && strcmp(argv[1], "sync"))) {
        fprintf(stderr, "Usage: %s async|sync [clients] [bench]\n",
                argv[0]);
        return 1;
    }

    async = !strcmp(argv[1], "async");

    if (argc > 2)
        expected = atoi(argv[2]);

    if (expected < 1 || expected > MAXC)
        return 1;

    bench = argc > 3 && !strcmp(argv[3], "bench");

    const char *path = async ? ASYNC_PATH : SYNC_PATH;

    setvbuf(stdout, NULL, _IOLBF, 0);

    for (int i = 0; i < MAXC; i++)
        clients[i].fd = -1;

    // Настраиваем обработчик сигнала
    if (async) {
        struct sigaction sa = {0};
        sigset_t blocked;

        sa.sa_handler = on_io;
        sigemptyset(&sa.sa_mask);

        sigemptyset(&blocked);
        sigaddset(&blocked, SIGIO);

        if (sigaction(SIGIO, &sa, NULL) == -1 ||
            sigprocmask(SIG_BLOCK, &blocked, &mask) == -1) {
            perror("signal setup");
            return 1;
        }

        sigdelset(&mask, SIGIO);
    }

    // Создаём серверный сокет
    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    if (bind(server_fd, (struct sockaddr *)&addr,
             sizeof(addr)) == -1) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, MAXC) == -1) {
        perror("listen");
        close(server_fd);
        unlink(path);
        return 1;
    }

    start = now();

    printf("Server [%s] started, pid=%d\n",
           async ? "ASYNC" : "SYNC", (int)getpid());

    int result = async ? run_async() : run_sync();

    double elapsed = last - first;

    printf("\n[%s] Clients=%d Messages=%ld Bytes=%ld Signals=%ld\n",
           async ? "ASYNC" : "SYNC",
           connected, messages, bytes, signals);

    printf("[%s] Receive time=%.3fs Speed=%.1f msg/s\n",
           async ? "ASYNC" : "SYNC", elapsed,
           elapsed > 0 ? messages / elapsed : 0);

    for (int i = 0; i < MAXC; i++)
        if (clients[i].fd != -1)
            close(clients[i].fd);

    close(server_fd);
    unlink(path);

    return result;
}