/*
 * myfind - recursively print files and directories under a root.
 *
 */

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fnmatch.h>     /* fnmatch() */

#include <dirent.h>      /* opendir, readdir, closedir, struct dirent */
#include <sys/types.h>
#include <sys/stat.h>    /* lstat, S_ISDIR, S_ISREG */
#include <unistd.h>      /* getcwd */
#include <limits.h>      /* PATH_MAX */

/* Options gathered from the command line. */
typedef struct {
    int type_filter;          /* 0 = none, 'f' = files, 'd' = dirs */
    const char *name_pattern; /* NULL means no name filter */
} Options;

/*
 * Print `fullpath` if it passes the active filters.
 *
 * Interfaces used: lstat(), S_ISREG()/S_ISDIR()  <sys/stat.h>,
 *                  fnmatch()  <fnmatch.h>
 */
static void maybe_print(const char *fullpath, const char *name,
                        const Options *opt)
{
    struct stat st;

    if (lstat(fullpath, &st) == -1) {
        perror(fullpath);
        return;
    }

    if (opt->type_filter == 'f' && !S_ISREG(st.st_mode))
        return;
    if (opt->type_filter == 'd' && !S_ISDIR(st.st_mode))
        return;

    if (opt->name_pattern != NULL &&
        fnmatch(opt->name_pattern, name, 0) != 0)
        return;

    printf("%s\n", fullpath);
}

/*
 * Depth-first walk of the tree rooted at `dirpath`.
 *
 * Interfaces used: opendir(), readdir(), closedir()  <dirent.h>,
 *                  lstat(), S_ISDIR()  <sys/stat.h>,
 *                  snprintf()  <stdio.h>
 */
static void walk(const char *dirpath, const Options *opt)
{
    DIR *dirp;
    struct dirent *entry;
    char fullpath[PATH_MAX];

    /*
     * Interface used: opendir()
     */
    dirp = opendir(dirpath);

    if (dirp == NULL) {
        fprintf(stderr, "%s: ", dirpath);
        perror("");
        return;
    }

    while ((entry = readdir(dirp)) != NULL) {
        struct stat st;

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(fullpath, sizeof(fullpath), "%s/%s",
                 dirpath, entry->d_name);

        maybe_print(fullpath, entry->d_name, opt);

        /*
         * Interface used: lstat(), S_ISDIR()
         */
        st = lstat(fullpath, &st);
        if S_ISDIR(st.st_mode) { // recursively walk subdirs
          walk(fullpath, opt);
        }
    }

    closedir(dirp);
}

int main(int argc, char *argv[])
{
    Options opt;
    const char *root = NULL;
    char cwd[PATH_MAX];
    int i;

    memset(&opt, 0, sizeof(opt));

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-type") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Usage: %s [-type f|d] [-name pattern] [root]\n", argv[0]);
                return EXIT_FAILURE;
            }
            i++;
            if (strcmp(argv[i], "f") == 0)
                opt.type_filter = 'f';
            else if (strcmp(argv[i], "d") == 0)
                opt.type_filter = 'd';
            else {
                fprintf(stderr, "%s: -type must be 'f' or 'd'\n", argv[0]);
                return EXIT_FAILURE;
            }
        } else if (strcmp(argv[i], "-name") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Usage: %s [-type f|d] [-name pattern] [root]\n", argv[0]);
                return EXIT_FAILURE;
            }
            i++;
            opt.name_pattern = argv[i];
        } else if (root == NULL) {
            root = argv[i];
        } else {
            fprintf(stderr, "Usage: %s [-type f|d] [-name pattern] [root]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (root == NULL) {
        /* Interface used: getcwd()  <unistd.h> */
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            perror("getcwd");
            return EXIT_FAILURE;
        }
        root = cwd;
    }

    walk(root, &opt);
    return EXIT_SUCCESS;
}
