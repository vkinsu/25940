#include <stdio.h>
#include <signal.h>
#include <unistd.h>

static volatile sig_atomic_t count = 0;
static volatile sig_atomic_t done = 0;

static void handle(int sig)
{
    if (sig == SIGINT) {
        write(1, "\a", 1);
        count++;
    } else {
        done = 1;
    }
}

int main(void)
{
    struct sigaction action = {0};
    sigset_t old;
    action.sa_handler = handle;
    sigemptyset(&action.sa_mask);
    sigaddset(&action.sa_mask, SIGINT);
    sigaddset(&action.sa_mask, SIGQUIT);

    if (sigprocmask(SIG_BLOCK, &action.sa_mask, &old) == -1 ||
        sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGQUIT, &action, NULL) == -1) {
        perror("signal setup");
        return 1;
    }

    while (!done) sigsuspend(&old);
    printf("\nBeeps: %d\n", (int)count);
    return 0;
}
