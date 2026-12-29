#include <stdio.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <libgen.h>

static int show(char *path)
{
    struct stat st;
    char mode[] = "----------";
    char date[32], size[32] = "", owner[128], group[128];

    if (lstat(path, &st) == -1) {
        perror(path);
        return 1;
    }
    if (S_ISDIR(st.st_mode)) mode[0] = 'd';
    else if (!S_ISREG(st.st_mode)) mode[0] = '?';

    for (int i = 0; i < 9; i++)
        if (st.st_mode & (0400 >> i)) mode[i + 1] = "rwx"[i % 3];

    struct passwd *pw = getpwuid(st.st_uid);
    if (pw) snprintf(owner, sizeof(owner), "%s", pw->pw_name);
    else snprintf(owner, sizeof(owner), "%lu", (unsigned long)st.st_uid);

    struct group *gr = getgrgid(st.st_gid);
    if (gr) snprintf(group, sizeof(group), "%s", gr->gr_name);
    else snprintf(group, sizeof(group), "%lu", (unsigned long)st.st_gid);

    if (S_ISREG(st.st_mode))
        snprintf(size, sizeof(size), "%lld", (long long)st.st_size);
    strftime(date, sizeof(date), "%Y-%m-%d %H:%M", localtime(&st.st_mtime));
    printf("%s %4lu %-12s %-12s %10s %s %s\n", mode,
           (unsigned long)st.st_nlink, owner, group, size, date, basename(path));
    return 0;
}

int main(int argc, char **argv)
{
    int errors = 0;
    char current[] = ".";
    if (argc == 1) return show(current);
    for (int i = 1; i < argc; i++)
        if (show(argv[i])) errors = 1;
    return errors;
}
