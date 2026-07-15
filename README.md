# CVFS — Customised Virtual File System

A simplified in-memory virtual file system written in C, simulating core OS
file-system concepts through a custom interactive shell.

## What it does

CVFS mimics how a real file system manages files at the kernel level:

- **Inodes** — metadata (filename, size, permissions) stored separately from data, like a real inode table
- **File Table** — tracks open file descriptors, read/write offsets, and access mode, similar to the OS's open file table
- **System calls** — `create`, `open`, `read`, `write`, `lseek`, `close`, `delete` implemented from scratch, no OS file APIs used for the actual storage — everything lives in memory arrays

## Why I built this

To understand what actually happens "under the hood" when a program calls
`open()`, `read()`, or `write()` on a real OS — by implementing the same
abstractions (inode table, file descriptor table, offsets, permission checks)
myself instead of just using them.

## Commands

```
create <filename> <perm>   # perm: 1=read, 2=write, 3=read+write
open <filename> <mode>
write <fd> <text>
read <fd> <nbytes>
close <fd>
delete <filename>
ls
stat <filename>
help
exit
```

## Build & Run

```bash
gcc -o vfs vfs.c -Wall
./vfs
```

## Example session

```
cvfs> create notes.txt 3
File 'notes.txt' created (inode 0).
cvfs> open notes.txt 3
File 'notes.txt' opened (fd 0).
cvfs> write 0 Hello from CVFS
Wrote 15 bytes to fd 0.
cvfs> read 0 50
Data: Hello from CVFS
cvfs> stat notes.txt
Filename   : notes.txt
Inode No.  : 0
Size       : 15 bytes
Permission : 3 (1=R,2=W,3=RW)
```

## Design notes

- Fixed-size inode table (50 files) and file table (20 concurrent opens) — mirrors how real file systems have fixed limits
- Permission checks happen at `open()` time, not `read`/`write` time, matching real OS behavior
- `lseek` supports both absolute (`SEEK_SET`) and relative (`SEEK_CUR`) repositioning

## Possible extensions

- Persist the "disk" to an actual file so data survives restarts
- Add directory support (currently flat namespace)
- Add a `cp`/`rename` command

## Author

Saniya Gharge
