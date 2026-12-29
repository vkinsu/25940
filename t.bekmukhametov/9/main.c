#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void)
{
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        execlp("cat", "cat", "long.txt", (char *)NULL);
        perror("cat");
        _exit(1);
    }
    printf("Parent: child PID = %ld\n", (long)pid);
    fflush(stdout);
    if (wait(NULL) == -1) {
        perror("wait");
        return 1;
    }
    printf("Parent: child finished\n");
    return 0;
}
