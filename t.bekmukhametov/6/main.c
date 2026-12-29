#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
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
    char ch;
    for (;;) {
        ssize_t result = read(fd, &ch, 1);
        if (result < 0) {
            perror("read");
            return 1;
        }
        if (result == 1 && ch != '\n') continue;
        off_t end = lseek(fd, 0L, SEEK_CUR);
        if (end == -1) {
            perror("lseek");
            return 1;
        }
        if (end == start) break;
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
            char buffer[1024];
            ssize_t len;
            if (lseek(fd, 0, SEEK_SET) == -1) {
                perror("lseek");
                break;
            }
            while ((len = read(fd, buffer, sizeof(buffer))) > 0)
                fwrite(buffer, 1, len, stdout);
            if (len < 0) perror("read");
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
        if (lseek(fd, row.start, SEEK_SET) == -1) {
            perror("lseek");
            break;
        }
        char *text = malloc(row.length);
        if (!text) {
            perror("malloc");
            break;
        }
        if (read(fd, text, row.length) != (ssize_t)row.length) {
            fprintf(stderr, "Cannot read line\n");
            free(text);
            break;
        }
        fwrite(text, 1, row.length, stdout);
        if (text[row.length - 1] != '\n') putchar('\n');
        free(text);
    }

    free(table);
    close(fd);
    return 0;
}
