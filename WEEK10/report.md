# Chapter 39

1. mystat.c satisfies the question because it calls the stat() system call on a given path, then prints the file size, the number of 512-byte blocks allocated, the hard-link count, the inode and device numbers, the uid/gid, the last-modified time, and a `ls`-style permission string built from the st_mode permission bits.  A directory's link count is the number of subdirectories + 2. This is because it will always have one link for the directories name in its parent and one for "." which points back to itself.

2. myls.c satisfies the question because it opens a directory with opendir() and iterates it with readdir(), printing just the entry names by default, and when passed `-l` it calls stat() on each entry and prints the owner, group, permissions, link count, size, and modification time obtained from the struct stat.

3. mytail.c satisfies the question because it does not read the whole file: it uses fstat() to get the size, then lseek()s to near the end, read()s a block backwards, counts newlines until it has found the requested number of lines, and finally lseek()s to that boundary and read()s from there to EOF to print the last n lines.

4. myfind.c satisfies the question because it recursively walks the file-system tree starting at a given root (defaulting to getcwd()), using opendir()/readdir()/closedir() on each directory and lstat() to detect subdirectories without following symlinks, and it also supports the find-like options `-type f`, `-type d`, and `-name pattern`.

# Chapter 40

1. For this question I ran the following:

```bash
$ python3 vsfs.py -n 6 -s 17 -c
Initial state
inode bitmap  10000000
inodes       [d a:0 r:2][][][][][][][]
data bitmap   10000000
data         [(.,0) (..,0)][][][][][][][]

mkdir("/u");
inode bitmap  11000000
inodes       [d a:0 r:3][d a:1 r:2][][][][][][]
data bitmap   11000000
data         [(.,0) (..,0) (u,1)][(.,1) (..,0)][][][][][][]

creat("/a");
inode bitmap  11100000
inodes       [d a:0 r:3][d a:1 r:2][f a:-1 r:1][][][][][]
data bitmap   11000000
data         [(.,0) (..,0) (u,1) (a,2)][(.,1) (..,0)][][][][][][]

unlink("/a");
inode bitmap  11000000
inodes       [d a:0 r:3][d a:1 r:2][][][][][][]
data bitmap   11000000
data         [(.,0) (..,0) (u,1)][(.,1) (..,0)][][][][][][]

mkdir("/z");
inode bitmap  11100000
inodes       [d a:0 r:4][d a:1 r:2][d a:2 r:2][][][][][]
data bitmap   11100000
data         [(.,0) (..,0) (u,1) (z,2)][(.,1) (..,0)][(.,2) (..,0)][][][][][]

mkdir("/s");
inode bitmap  11110000
inodes       [d a:0 r:5][d a:1 r:2][d a:2 r:2][d a:3 r:2][][][][]
data bitmap   11110000
data         [(.,0) (..,0) (u,1) (z,2) (s,3)][(.,1) (..,0)][(.,2) (..,0)][(.,3) (..,0)][][][][]

creat("/z/x");
inode bitmap  11111000
inodes       [d a:0 r:5][d a:1 r:2][d a:2 r:2][d a:3 r:2][f a:-1 r:1][][][]
data bitmap   11110000
data         [(.,0) (..,0) (u,1) (z,2) (s,3)][(.,1) (..,0)][(.,2) (..,0) (x,4)][(.,3) (..,0)][][][][]
```

```bash
$ python3 vsfs.py -n 6 -s 18 -c
mkdir("/f");
creat("/s");
mkdir("/h");
fd=open("/s", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
creat("/f/o");
creat("/c");
```

```bash
$ python3 vsfs.py -n 6 -s 19 -c
creat("/k");
creat("/g");
fd=open("/k", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
link("/k", "/b");
link("/b", "/t");
unlink("/k");
```

```bash
$ python3 vsfs.py -n 6 -s 20 -c
creat("/x");
fd=open("/x", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
creat("/k");
creat("/y");
unlink("/x");
unlink("/y");
```

From state alone we can tell each op apart. When creat is run a few things always happen: a new inode appears, the data bitmap is unchanged, and the parent dir gains (name, inum). When a `mkdir` happens the inode bitmap gains a 1, a new inode is [d a:X r:2], the data bitmap is incremented by 1, and the new datablock holds new and parent. For writes the inode bitmap remains unchanged, but the inodes address changes from -1 to a real block, the data bitmap gains a 1 and the new data blcok holds a single `g` char. For a link the inode bitmaps stays the same, the target inode's refcount increases and the parent dir gains an entry pointing to the existing inode. In the case of an unlink we see the refs go down (e.g. r:1 -> []), its bit clears, if any data block was allocated it is freed, the refcount drop sand the dir entry is removed (if there was anything)

2.

```bash
$ python3 vsfs.py -n 6 -s 21 -r -c
mkdir("/o");
creat("/b");
creat("/o/q");
fd=open("/b", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
fd=open("/o/q", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
creat("/o/j");
```

```bash
$ python3 vsfs.py -n 6 -s 22 -r -c
creat("/z");
fd=open("/z", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
unlink("/z");
creat("/y");
link("/y", "/s");
creat("/e");
```

```bash
$ python3 vsfs.py -n 6 -s 23 -r -c
mkdir("/c");
creat("/c/t");
unlink("/c/t");
creat("/c/q");
creat("/c/j");
link("/c/q", "/c/h");
```

```bash
$ python3 vsfs.py -n 6 -s 24 -r -c
mkdir("/z");
creat("/z/t");
creat("/z/z");
fd=open("/z/z", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
creat("/y");
fd=open("/y", O_WRONLY|O_APPEND); write(fd, buf, BLOCKSIZE); close(fd);
```

Both of the allocation routines are first-fit, lowest-free-index. bitmal.alloc() scans from index 0 and returns the first 0 it finds. New inodes and data blocks are allocated in ascending order. The freed slots are the first ones to be reused. We can see this in Inodes being allocated in 1,2,3,4, ... The data blocks are also allocated like this. We see freed slots reused first, see seed 22 for an example.

3.

```bash
$ python3 vsfs.py -n 100 -d 2 -p -c
Initial state
inode bitmap  10000000
inodes       [d a:0 r:2][][][][][][][]
data bitmap   10
data         [(.,0) (..,0)][]

mkdir("/g");
File system out of data blocks; rerun with more via command-line flag?
```

```bash
$ python3 vsfs.py -n 100 -d 3 -p -c
Initial state
inode bitmap  10000000
data bitmap   100
data         [(.,0) (..,0)][][]

mkdir("/g");
creat("/q");
creat("/u");
link("/u", "/x");
mkdir("/t");
File system out of data blocks; rerun with more via command-line flag?
```

The run aborts almost immediately. The sim exits the moment that numFree is 0. With only 2 data blocks consumed by root it can survive 100 requests. The first op that needs a data block fills the last block and kills the run. empty regular files and hard links succeed. Everything that needs to allocate a data block such as mkdir or write will fail. The end state is a bunch of empty files and links with at most one non-empty file or subdirectory.

4.

```bash
$ python3 vsfs.py -n 100 -i 2 -p -c
Initial state
inode bitmap  10
inodes       [d a:0 r:2][]
data bitmap   10000000
data         [(.,0) (..,0)][][][][][][][]

mkdir("/g");
File system out of inodes; rerun with more via command-line flag?
```

With 2 inodes the first creat or mkdir uses the last inode and the sim exits. At most one creat or mkdir can succeed. When the file or directory exits an append or write on it still succeeds and a link can succeed. The one file can gain a data block and multiple hard links. Every further creat and mkdir will fail. There is no free inode so they will return "no inodes left" and get retried until the run dies. In the final state we see a root plus a single entry. Either one empty/single-block regular file or a subdirectory. In the case of a directory the root's refcount is 3 and if it is a file the refcount stays at 2.
