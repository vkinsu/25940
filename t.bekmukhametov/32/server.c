#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/filio.h>

#define MAX_CLIENTS 32

static volatile sig_atomic_t stop = 0;

static void wakeup(int sig)
{
    if (sig == SIGINT) stop = 1;
}

static int watch(int fd)
{
    int on = 1;
    if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1 ||
        fcntl(fd, F_SETOWN, getpid()) == -1 ||
        ioctl(fd, FIOASYNC, &on) == -1) {
        perror("async socket");
        return -1;
    }
    return 0;
}

int main(void)
{
    int clients[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; i++) clients[i] = -1;

    struct sigaction action = {0};
    sigset_t old;
    action.sa_handler = wakeup;
    sigemptyset(&action.sa_mask);
    sigaddset(&action.sa_mask, SIGIO);
    sigaddset(&action.sa_mask, SIGINT);
    if (sigprocmask(SIG_BLOCK, &action.sa_mask, &old) == -1 ||
        sigaction(SIGIO, &action, NULL) == -1 ||
        sigaction(SIGINT, &action, NULL) == -1) {
        perror("signal setup");
        return 1;
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "task32.sock");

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
    if (watch(fd) == -1) {
        unlink(addr.sun_path);
        return 1;
    }

    while (!stop) {
        int client;
        while ((client = accept(fd, NULL, NULL)) >= 0) {
            int i = 0;
            while (i < MAX_CLIENTS && clients[i] != -1) i++;
            if (i == MAX_CLIENTS || watch(client) == -1)
                close(client);
            else
                clients[i] = client;
        }
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("accept");
            break;
        }

        int received = 0;
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i] == -1) continue;
            unsigned char buf[512];
            ssize_t n;
            n = read(clients[i], buf, sizeof(buf));
            if (n > 0) {
                received = 1;
                for (ssize_t j = 0; j < n; j++)
                    putchar(toupper(buf[j]));
                fflush(stdout);
                continue;
            }
            if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
                close(clients[i]);
                clients[i] = -1;
            }
        }
        if (!received) sigsuspend(&old);
    }

    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i] != -1) close(clients[i]);
    close(fd);
    unlink(addr.sun_path);
    return 0;
}
