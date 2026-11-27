/*
 * mytail - print the last n lines of a file, efficiently.
 */

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* file and system APIs */
#include <fcntl.h>       /* open, O_RDONLY */
#include <unistd.h>      /* lseek, read, close */
#include <sys/types.h>
#include <sys/stat.h>    /* fstat, struct stat */

#define BUFSIZE 4096

/*
 * Print the last `nlines` lines of the file named `path`.
 *
 * Interfaces used: open(), lseek(), read(), close()  <fcntl.h>/<unistd.h>,
 *                  fstat()  <sys/stat.h>, malloc()/free()  <stdlib.h>,
 *                  fwrite()  <stdio.h>
 */
static void tail_file(const char *path, int nlines)
{
    int fd;
    struct stat st;
    char *buf;
    off_t pos;          /* where the current backward block begins */
    long newlines;      /* newlines seen while scanning backwards */
    off_t start;        /* offset of the first byte we want to print */

    if (nlines <= 0)
        return;         /* nothing to print */

    (void)path;  /* used by your open() call below */

    /*
     * Interface used: open()
     */
    fd = open(path, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return;
    }

    if (fstat(fd, &st) == -1) {         /* we can get file size without opening twice using the fd */
        perror("fstat");
        close(fd);
        return;
    }

    buf = malloc(BUFSIZE);
    if (buf == NULL) {
        perror("malloc");
        close(fd);
        return;
    }

    pos = st.st_size;

    /*
     * If the file ends in '\n', that newline only terminates the last
     * line; it does not begin a new (empty) line.  Skip it so the line
     * count comes out right (e.g. "a\nb\nc\n" is 3 lines, not 4).
     */
    if (pos > 0) {
        char last;
        if (lseek(fd, pos - 1, SEEK_SET) != -1 &&
            read(fd, &last, 1) == 1 && last == '\n')
            pos -= 1;
    }

    newlines = 0;
    start = 0;

    /* Scan backwards one block at a time until we have seen n lines. */
    while (pos > 0 && newlines < nlines) {
        size_t want = (pos >= (off_t)BUFSIZE) ? BUFSIZE : (size_t)pos;
        ssize_t got;
        ssize_t j;

        pos -= (off_t)want;                     /* move the window back */

        /*
         * Interface used: lseek()
         */
        if (lseek(fd, pos, SEEK_SET) == -1) {
            perror("lseek");
            break;
        }

        got = read(fd, buf, want);
        if (got <= 0)
            break;

        /* count newlines from the end of this block toward the start */
        for (j = got - 1; j >= 0; j--) {
            if (buf[j] == '\n') {
                newlines++;
                if (newlines == nlines) {
                    start = pos + j + 1;        /* byte just after the nth '\n' */
                    break;
                }
            }
        }
        if (newlines == nlines)
            break;
    }

    /* print everything from `start` to end of file */
    if (lseek(fd, start, SEEK_SET) == -1) {
        perror("lseek");
    } else {
        ssize_t n;
        while ((n = read(fd, buf, BUFSIZE)) > 0)
            fwrite(buf, 1, (size_t)n, stdout);
    }

    free(buf);
    close(fd);
}

int main(int argc, char *argv[])
{
  int n;
  const char *path;
  const char *nstr;

  if (argc != 3) {
      fprintf(stderr, "Usage: %s -<n> file\n", argv[0]);
      return EXIT_FAILURE;
  }

  /* argv[1] looks like "-20"; skip the '-' and parse the number. */
  nstr = argv[1];
  if (*nstr == '-')
      nstr++;
  n = atoi(nstr);

  if (n <= 0) {
      fprintf(stderr, "%s: line count must be a positive number\n", argv[0]);
      return EXIT_FAILURE;
  }

  path = argv[2];
  tail_file(path, n);
  return EXIT_SUCCESS;
}
