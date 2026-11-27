# Chapter 39

1. mystat.c satisfies the question because it calls the stat() system call on a given path, then prints the file size, the number of 512-byte blocks allocated, the hard-link count, the inode and device numbers, the uid/gid, the last-modified time, and a `ls`-style permission string built from the st_mode permission bits.  A directory's link count is the number of subdirectories + 2. This is because it will always have one link for the directories name in its parent and one for "." which points back to itself.

2. myls.c satisfies the question because it opens a directory with opendir() and iterates it with readdir(), printing just the entry names by default, and when passed `-l` it calls stat() on each entry and prints the owner, group, permissions, link count, size, and modification time obtained from the struct stat.

3. mytail.c satisfies the question because it does not read the whole file: it uses fstat() to get the size, then lseek()s to near the end, read()s a block backwards, counts newlines until it has found the requested number of lines, and finally lseek()s to that boundary and read()s from there to EOF to print the last n lines.

4. myfind.c satisfies the question because it recursively walks the file-system tree starting at a given root (defaulting to getcwd()), using opendir()/readdir()/closedir() on each directory and lstat() to detect subdirectories without following symlinks, and it also supports the find-like options `-type f`, `-type d`, and `-name pattern`.
