#include <stdio.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>

#define WIDTH 40

static void erase(int count)
{
    while (count-- > 0) printf("\b \b");
}

int main(void)
{
    struct termios old, mode;
    char line[WIDTH];
    int len = 0;
    unsigned char ch;

    if (tcgetattr(0, &old) == -1) {
        perror("tcgetattr");
        return 1;
    }
    mode = old;
    mode.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    mode.c_iflag &= ~(IXON | IXOFF);
    mode.c_cc[VMIN] = 1;
    mode.c_cc[VTIME] = 0;
    if (tcsetattr(0, TCSANOW, &mode) == -1) {
        perror("tcsetattr");
        return 1;
    }

    setbuf(stdout, NULL);
    while (read(0, &ch, 1) == 1) {
        if (ch == 4 && len == 0) {
            break;
        } else if (ch == '\n') {
            putchar('\n');
            len = 0;
        } else if (ch == old.c_cc[VERASE]) {
            if (len > 0) {
                erase(1);
                len--;
            }
        } else if (ch == old.c_cc[VKILL]) {
            erase(len);
            len = 0;
        } else if (ch == 23) {
            int before = len;
            while (len && line[len - 1] == ' ') len--;
            while (len && line[len - 1] != ' ') len--;
            erase(before - len);
        } else if (!isprint(ch)) {
            putchar('\a');
        } else {
            if (len == WIDTH) {
                int start = len;
                if (ch != ' ')
                    while (start && line[start - 1] != ' ') start--;
                if (start == 0) start = len;
                len -= start;
                erase(len);
                putchar('\n');
                memmove(line, line + start, len);
                fwrite(line, 1, len, stdout);
            }
            line[len++] = ch;
            putchar(ch);
        }
    }
    if (tcsetattr(0, TCSANOW, &old) == -1) {
        perror("tcsetattr");
        return 1;
    }
    return 0;
}
