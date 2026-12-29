#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <signal.h>

static volatile sig_atomic_t expired = 0;

static void timeout(int sig)
{
    (void)sig;
    expired = 1;
}

struct line {
    off_t start;
    size_t length;
};

int main(int argc, char **argv)
{
    struct line *table = NULL;
    int count = 0, capacity = 0;
    off_t start = 0;
    char input[64];
    if (argc != 2) {
        fprintf(stderr, "Usage: %s file\n", argv[0]);
        return 1;
    }
    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }
    struct stat info;
    if (fstat(fd, &info) == -1) {
        perror("fstat");
        return 1;
    }
    size_t size = info.st_size;
    if (size == 0) {
        close(fd);
        return 0;
    }
    char *data = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (data == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    for (size_t i = 0; i < size; i++) {
        if (data[i] != '\n' && i + 1 < size) continue;
        off_t end = i + 1;
        if (count == capacity) {
            capacity += 64;
            struct line *tmp = realloc(table, capacity * sizeof(*table));
            if (!tmp) {
                perror("realloc");
                return 1;
            }
            table = tmp;
        }
        table[count].start = start;
        table[count].length = end - start;
        count++;
        start = end;
    }

    struct sigaction action = {0};
    action.sa_handler = timeout;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGALRM, &action, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    for (;;) {
        printf("Line (1-%d, 0 = exit): ", count);
        fflush(stdout);
        alarm(5);
        char *answer = fgets(input, sizeof(input), stdin);
        alarm(0);
        if (expired) {
            putchar('\n');
            fwrite(data, 1, size, stdout);
            break;
        }
        if (!answer) break;
        char *end;
        long number = strtol(input, &end, 10);
        if (end == input || (*end && *end != '\n') || number < 0 || number > count) {
            puts("Invalid line number");
            continue;
        }
        if (number == 0) break;

        struct line row = table[number - 1];
        const char *text = data + row.start;
        fwrite(text, 1, row.length, stdout);
        if (text[row.length - 1] != '\n') putchar('\n');
    }

    free(table);
    munmap(data, size);
    return 0;
}
