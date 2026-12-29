#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <ulimit.h>
#include <sys/resource.h>

extern char **environ;

struct option_data {
    int key;
    char *arg;
};

int main(int argc, char **argv)
{
    size_t count = 0, capacity = 0;
    int key, i;
    char path[PATH_MAX], **p, *end;
    struct rlimit core;
    long value = 0;

    if (argc == 1) {
        fprintf(stderr, "Usage: %s -i -s -p -u -Ulimit -c -Csize -d -v -Vname=value\n", argv[0]);
        return 1;
    }

    for (i = 1; i < argc; i++)
        capacity += strlen(argv[i]);
    struct option_data *list = calloc(capacity, sizeof(*list));
    if (!list) {
        perror("calloc");
        return 1;
    }

    while ((key = getopt(argc, argv, "ispuU:cC:dvV:")) != -1) {
        if (key == '?') {
            free(list);
            return 1;
        }
        list[count].key = key;
        list[count].arg = optarg;
        count++;
    }

    while (count > 0) {
        count--;
        key = list[count].key;
        char *arg = list[count].arg;
        if (key == 'U' || key == 'C') {
            errno = 0;
            value = strtol(arg, &end, 10);
            if (errno || end == arg || *end || value < 0) {
                fprintf(stderr, "Invalid limit: %s\n", arg);
                continue;
            }
        }
        switch (key) {
        case 'i':
            printf("UID=%ld EUID=%ld GID=%ld EGID=%ld\n",
                   (long)getuid(), (long)geteuid(), (long)getgid(), (long)getegid());
            break;
        case 's':
            if (setpgid(0, 0) == -1) perror("setpgid");
            break;
        case 'p':
            printf("PID=%ld PPID=%ld PGID=%ld\n",
                   (long)getpid(), (long)getppid(), (long)getpgrp());
            break;
        case 'u':
            value = ulimit(UL_GETFSIZE, 0L);
            if (value == -1) perror("ulimit");
            else printf("ulimit = %ld blocks\n", value);
            break;
        case 'U':
            if (ulimit(UL_SETFSIZE, value) == -1) perror("ulimit");
            break;
        case 'c':
        case 'C':
            if (getrlimit(RLIMIT_CORE, &core) == -1) {
                perror("getrlimit");
            } else if (key == 'C') {
                core.rlim_cur = value;
                if (setrlimit(RLIMIT_CORE, &core) == -1) perror("setrlimit");
            } else if (core.rlim_cur == RLIM_INFINITY) {
                puts("core = unlimited");
            } else {
                printf("core = %llu bytes\n", (unsigned long long)core.rlim_cur);
            }
            break;
        case 'd':
            if (getcwd(path, sizeof(path))) puts(path);
            else perror("getcwd");
            break;
        case 'v':
            for (p = environ; *p; p++) puts(*p);
            break;
        case 'V':
            if (!strchr(arg, '=') || arg[0] == '=')
                fprintf(stderr, "Expected name=value\n");
            else if (putenv(arg) != 0) perror("putenv");
            break;
        }
    }
    free(list);
    return 0;
}
