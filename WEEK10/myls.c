/*
 * myls - a simplified version of `ls`.
 */

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* directory access APIs */
#include <dirent.h>      /* opendir, readdir, closedir, struct dirent */
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#include <pwd.h>         /* getpwuid, struct passwd */
#include <grp.h>         /* getgrgid, struct group */
#include <limits.h>      /* PATH_MAX */

/* Defined at the bottom of this file. */
static void mode_to_string(mode_t mode, char buffer[11]);

/*
 * Print detailed information about one directory entry.
 *
 * `fullpath` is dirpath + "/" + name, assembled by the caller.
 *
 * Interfaces used: lstat(), getpwuid(), getgrgid(), ctime()
 */
static void print_long_entry(const char *dirpath, const char *name,
                             const char *fullpath)
{
    struct stat st;
    struct passwd *pw;
    struct group  *gr;
    char mode_str[11];
    char user[32], group[32];
    char *t;

    (void)dirpath;
    (void)fullpath;

    /*
     * Interface used: lstat()
     */
    err = lstat(fullpath, &st);
    if (err == -1) {
      perror(fullpath);
      return;
    }

    mode_to_string(st.st_mode, mode_str);

    pw = getpwuid(st.st_uid);   /* NULL if the uid has no name */
    gr = getgrgid(st.st_gid);   /* NULL if the gid has no name */

    if (pw) {
      snprintf(user, sizeof(user), "%s", pw->pw_name);
    } else {
      snprintf(user, sizeof(user), "%lu", (unsigned long)st.st_uid);
    }

    if (gr) snprintf(group, sizeof(group), "%s", gr->gr_name);
    else    snprintf(group, sizeof(group), "%lu", (unsigned long)st.st_gid);

    t = ctime(&st.st_mtime);            /* "Mon Jun 15 10:30:00 2020\n" */
    t[strlen(t) - 1] = '\0';            /* drop the newline ctime() adds */

    printf("%s %3lu %-8s %-8s %8lld %s %s\n",
           mode_str,
           (unsigned long)st.st_nlink,
           user,
           group,
           (long long)st.st_size,
           t,
           name);
}

/*
 * List the contents of `dirpath`.
 *
 * Interfaces used: opendir(), readdir(), closedir()  <dirent.h>,
 *                  snprintf(), strcmp()
 */
static int list_directory(const char *dirpath, int long_format)
{
    DIR *dirp;
    struct dirent *entry;
    char fullpath[PATH_MAX];

    /*
     * Interface used: opendir()
     */
    dirp = opendir(dirpath);

    if (dirp == NULL) {
        perror(dirpath);
        return -1;
    }

    while ((entry = readdir(dirp)) != NULL) {
        /* skip the "." and ".." pseudo-entries */
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        if (!long_format) {
            printf("%s\n", entry->d_name);
            continue;
        }

        /* build full path ("dir/name"); a stray double slash is harmless */
        snprintf(fullpath, sizeof(fullpath), "%s/%s",
                 dirpath, entry->d_name);
        print_long_entry(dirpath, entry->d_name, fullpath);
    }

    closedir(dirp);
    return 0;
}

int main(int argc, char *argv[])
{
    int long_format = 0;
    const char *dirpath = NULL;
    char cwd[PATH_MAX];
    int i;

    /* optional "-l" flag, then at most one directory operand */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-l") == 0) {
            long_format = 1;
        } else if (dirpath == NULL) {
            dirpath = argv[i];
        } else {
            fprintf(stderr, "Usage: %s [-l] [directory]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (dirpath == NULL) {
        /* Interface used: getcwd()  <unistd.h> */
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            perror("getcwd");
            return EXIT_FAILURE;
        }
        dirpath = cwd;
    }

    return list_directory(dirpath, long_format) == 0
               ? EXIT_SUCCESS : EXIT_FAILURE;
}

/*
 * Interfaces used: S_IS* macros and S_I* masks from <sys/stat.h>.
 */
static void mode_to_string(mode_t mode, char buffer[11])
{
    if (S_ISDIR(mode))       buffer[0] = 'd';
    else if (S_ISLNK(mode))  buffer[0] = 'l';
    else if (S_ISCHR(mode))  buffer[0] = 'c';
    else if (S_ISBLK(mode))  buffer[0] = 'b';
    else if (S_ISFIFO(mode)) buffer[0] = 'p';
    else if (S_ISSOCK(mode)) buffer[0] = 's';
    else                     buffer[0] = '-';

    buffer[1] = (mode & S_IRUSR) ? 'r' : '-';
    buffer[2] = (mode & S_IWUSR) ? 'w' : '-';
    buffer[3] = (mode & S_IXUSR) ? 'x' : '-';
    buffer[4] = (mode & S_IRGRP) ? 'r' : '-';
    buffer[5] = (mode & S_IWGRP) ? 'w' : '-';
    buffer[6] = (mode & S_IXGRP) ? 'x' : '-';
    buffer[7] = (mode & S_IROTH) ? 'r' : '-';
    buffer[8] = (mode & S_IWOTH) ? 'w' : '-';
    buffer[9] = (mode & S_IXOTH) ? 'x' : '-';
    buffer[10] = '\0';
}
