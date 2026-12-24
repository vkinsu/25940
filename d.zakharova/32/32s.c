#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <stropts.h>
#include <sys/stropts.h>

#define SOCK_PATH "link32"
#define BUFSIZE   8192
#define MAX_FD    1024

static volatile sig_atomic_t fd_ready[MAX_FD];
static volatile sig_atomic_t listen_ready = 0;

static void on_sigpoll(int sig) {
    (void)sig;
    listen_ready = 1;
}

static int set_async(int fd) {
    if (fcntl(fd, F_SETOWN, getpid()) == -1) {
        perror("F_SETOWN");
        return -1;
    }

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) { perror("F_GETFL"); return -1; }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("F_SETFL");
        return -1;
    }

    int mask = S_INPUT | S_RDNORM | S_ERROR | S_HANGUP;
    if (ioctl(fd, I_SETSIG, mask) == -1) {
        perror("I_SETSIG");
        return -1;
    }
    return 0;
}

int main(void) {
    int sd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sd == -1) { perror("Cannot open a socket"); return 1; }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);
    unlink(SOCK_PATH);

    if (bind(sd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("Cannot bind a socket");
        return 1;
    }
    if (listen(sd, 5) == -1) {
        perror("Listen error");
        return 1;
    }

    
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigpoll;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;          
    if (sigaction(SIGPOLL, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    if (set_async(sd) == -1) return 1;

    char buffer[BUFSIZE];

    while (1) {
        if (!listen_ready) {
            pause();
        }
        listen_ready = 0;

        for (;;) {
            int cd = accept(sd, NULL, NULL);
            if (cd == -1) {
                if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
                    break;
                perror("Accept error");
                return 1;
            }
            if (cd >= MAX_FD) {
                fprintf(stderr, "too many clients\n");
                close(cd);
                continue;
            }
            if (set_async(cd) == -1) {
                close(cd);
                continue;
            }
            fd_ready[cd] = 1;
        }

        for (int fd = 0; fd < MAX_FD; ++fd) {
            if (!fd_ready[fd]) continue;

            int count = read(fd, buffer, BUFSIZE - 1);
            if (count > 0) {
                for (int i = 0; i < count; ++i)
                    buffer[i] = toupper((unsigned char)buffer[i]);
                buffer[count] = 0;
                puts(buffer);
            } else if (count == 0) {
                close(fd);
                fd_ready[fd] = 0;
            } else {
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                    perror("read");
                    close(fd);
                    fd_ready[fd] = 0;
                }
            }
        }
    }

    close(sd);
    return 0;
}
