
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <string.h>
#include <libgen.h>

void get_permissions(mode_t mode, char *permissions) {
    if (S_ISDIR(mode))
        permissions[0] = 'd';
    else if (S_ISREG(mode))
        permissions[0] = '-';
    else
        permissions[0] = '?';

    permissions[1] = (mode & S_IRUSR) ? 'r' : '-';
    permissions[2] = (mode & S_IWUSR) ? 'w' : '-';
    permissions[3] = (mode & S_IXUSR) ? 'x' : '-';

    permissions[4] = (mode & S_IRGRP) ? 'r' : '-';
    permissions[5] = (mode & S_IWGRP) ? 'w' : '-';
    permissions[6] = (mode & S_IXGRP) ? 'x' : '-';

    permissions[7] = (mode & S_IROTH) ? 'r' : '-';
    permissions[8] = (mode & S_IWOTH) ? 'w' : '-';
    permissions[9] = (mode & S_IXOTH) ? 'x' : '-';

    permissions[10] = '\0';
}

void print_file(const char *path) {
    struct stat st;

    if (lstat(path, &st) == -1) {
        perror(path);
        return;
    }

    char permissions[11];
    get_permissions(st.st_mode, permissions);

    struct passwd *owner = getpwuid(st.st_uid);
    struct group *group = getgrgid(st.st_gid);

    const char *owner_name = owner ? owner->pw_name : "?";
    const char *group_name = group ? group->gr_name : "?";

    char date[32];
    time_t now = time(NULL);
    struct tm *file_time = localtime(&st.st_mtime);

    if (file_time == NULL) {
        strcpy(date, "?");
    } else {
        double age = difftime(now, st.st_mtime);

        if (age > 180 * 24 * 60 * 60)
            strftime(date, sizeof(date), "%b %e %Y", file_time);
        else
            strftime(date, sizeof(date), "%b %e %H:%M", file_time);
    }

    char *path_copy = strdup(path);

    if (path_copy == NULL) {
        perror("strdup");
        return;
    }

    char *filename = basename(path_copy);

    if (S_ISREG(st.st_mode)) {
        printf("%-10s %3lu %-8s %-8s %8lld %-12s %s\n",
               permissions,
               (unsigned long)st.st_nlink,
               owner_name,
               group_name,
               (long long)st.st_size,
               date,
               filename);
    } else {
        printf("%-10s %3lu %-8s %-8s %8s %-12s %s\n",
               permissions,
               (unsigned long)st.st_nlink,
               owner_name,
               group_name,
               "",
               date,
               filename);
    }

    free(path_copy);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s file...\n", argv[0]);
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        print_file(argv[i]);
    }

    return 0;
}

