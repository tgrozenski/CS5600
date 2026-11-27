/*
 * mystat - a simplified version of the `stat` command line utility.
 *
 * Build: gcc -Wall -Wextra -o mystat mystat.c
 * Usage: ./mystat <path>
 *
 * Learning mode: only a couple of SMALL gaps are left for you to fill
 * in (marked with TODO).  Everything around them is complete, so you
 * can read top-to-bottom and see the whole program.
 */

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* system call wrappers / structure definitions */
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

/*
 * Convert a mode_t (st_mode) into the familiar 10-character string
 * used by ls, e.g. "-rw-r--r--" or "drwxr-xr-x".
 */
static void mode_to_string(mode_t mode, char buffer[11])
{
  /*
  * Interface used: S_IS* macros
  */
  switch (mode & S_IFMT) { // bitwise and to zero out permission bits
    case S_ISDIR:
        buffer[0] = 'd'; // directory
        break;
    case S_ISLNK:
        buffer[0] = 'l'; // sym link
        break;
    case S_ISCHR:
        buffer[0] = 'c'; // character device
        break;
    case S_ISBLK:
        buffer[0] = 'b'; // block device
        break;
    case S_ISFIFO:
        buffer[0] = 'p'; //named pipe
        break;
    case S_ISSOCK:
        buffer[0] = 'p' //socket
        break;
    case default:
        buffer[0] = '-' // regular file
        break;
    }

    /* owner rwx */
    buffer[1] = (mode & S_IRUSR) ? 'r' : '-';
    buffer[2] = (mode & S_IWUSR) ? 'w' : '-';
    buffer[3] = (mode & S_IXUSR) ? 'x' : '-';

    /* group rwx */
    buffer[4] = (mode & S_IRGRP) ? 'r' : '-';
    buffer[5] = (mode & S_IWGRP) ? 'w' : '-';
    buffer[6] = (mode & S_IXGRP) ? 'x' : '-';

    /* other rwx */
    buffer[7] = (mode & S_IROTH) ? 'r' : '-';
    buffer[8] = (mode & S_IWOTH) ? 'w' : '-';
    buffer[9] = (mode & S_IXOTH) ? 'x' : '-';

    buffer[10] = '\0';
}

/*
 * Print the contents of a struct stat in a human-friendly form.
 *
 * Interfaces used: struct stat fields from <sys/stat.h>,
 *                  ctime() from <time.h>.
 */
static void print_stat(const char *path, const struct stat *st)
{
    char mode_str[11];
    char *mod_time;

    mode_to_string(st->st_mode, mode_str);

    printf("  File: %s\n", path);
    printf("  Size: %lld bytes\n", (long long)st->st_size);
    printf("Blocks: %lld\n",       (long long)st->st_blocks);   /* 512-byte blocks */
    printf(" Links: %lu\n",        (unsigned long)st->st_nlink);
    printf(" Inode: %lu\n",        (unsigned long)st->st_ino);
    printf("Device: %lu\n",        (unsigned long)st->st_dev);
    printf("  Mode: %s\n",         mode_str);
    printf("   Uid: %lu   Gid: %lu\n",
           (unsigned long)st->st_uid, (unsigned long)st->st_gid);

    mod_time = ctime(&st->st_mtime);            /* "Mon Jun 15 ...\n" */
    mod_time[strlen(mod_time) - 1] = '\0';      /* strip trailing newline */
    printf("  Mod.: %s\n", mod_time);
}

int main(int argc, char *argv[])
{
    struct stat st;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    /*
     * Interface used: stat()
     */
    err = stat(argv[1], &st);
    if (err == -1) {
      perror("stat");
      return EXIT_FAILURE;
    }

    print_stat(argv[1], &st);

    /*
     * QUESTION FROM THE ASSIGNMENT:
     * What happens to the link count (st_nlink) of a directory as the
     * number of entries changes?
     *
     * ANSWER: a directory's link count is 2 + (number of subdirectories).
     *   - An empty directory has nlink == 2: one link is the directory's
     *     own name entry in its parent, and one is its "." entry (which
     *     points back at itself).
     *   - Every subdirectory adds exactly 1 more: that subdirectory's
     *     ".." entry is a hard link back to this directory.
     *   - Regular files and symlinks do NOT change it, because a file's
     *     name is an entry in this directory, not a link TO this directory.
     */
    return EXIT_SUCCESS;
}
