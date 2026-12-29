#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <ctype.h>

int main(void)
{
    int fd[2];
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        unsigned char ch;
        close(fd[1]);
        while (read(fd[0], &ch, 1) == 1)
            putchar(toupper(ch));
        close(fd[0]);
        return 0;
    }

    const char text[] = "Hello, Unix! MiXeD CaSe\n";
    close(fd[0]);
    if (write(fd[1], text, sizeof(text) - 1) == -1) perror("write");
    close(fd[1]);
    wait(NULL);
    return 0;
}
