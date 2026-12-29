#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    time_t now;
    struct tm *sp;

    if (setenv("TZ", "PST8", 1) == -1) {
        perror("setenv");
        return 1;
    }
    tzset();
    time(&now);
    printf("%s", ctime(&now));

    sp = localtime(&now);
    printf("%02d/%02d/%04d %02d:%02d %s\n",
           sp->tm_mon + 1, sp->tm_mday, sp->tm_year + 1900,
           sp->tm_hour, sp->tm_min, tzname[sp->tm_isdst]);
    return 0;
}
