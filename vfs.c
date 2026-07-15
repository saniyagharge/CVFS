/*
 * CVFS - Customised Virtual File System
 * A simplified in-memory file system simulation with a custom shell.
 * Demonstrates: inodes, file table, open file descriptors, and core
 * system calls (create, open, read, write, close, delete, ls, stat).
 *
 * Author: Saniya Gharge
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_FILES 50
#define MAX_FILENAME 50
#define MAX_FILE_SIZE 1024
#define MAX_OPEN_FILES 20
#define PERM_READ 1
#define PERM_WRITE 2
#define PERM_READ_WRITE 3

/* ---------- Inode: metadata about a file ---------- */
typedef struct Inode {
    char filename[MAX_FILENAME];
    int inode_number;
    int file_size;
    int permission;
    int is_allocated;      /* 0 = free, 1 = in use */
    char data[MAX_FILE_SIZE];
} Inode;

/* ---------- File Table Entry: created when a file is opened ---------- */
typedef struct FileTableEntry {
    int inode_number;
    int read_offset;
    int write_offset;
    int mode;               /* permission the file was opened with */
    int is_open;
} FileTableEntry;

/* ---------- Global "disk" and open file table ---------- */
Inode inode_array[MAX_FILES];
FileTableEntry file_table[MAX_OPEN_FILES];

void vfs_init() {
    for (int i = 0; i < MAX_FILES; i++)
        inode_array[i].is_allocated = 0;
    for (int i = 0; i < MAX_OPEN_FILES; i++)
        file_table[i].is_open = 0;
}

/* find an inode by filename; returns index or -1 */
int find_inode(const char *filename) {
    for (int i = 0; i < MAX_FILES; i++)
        if (inode_array[i].is_allocated && strcmp(inode_array[i].filename, filename) == 0)
            return i;
    return -1;
}

/* find a free inode slot */
int get_free_inode() {
    for (int i = 0; i < MAX_FILES; i++)
        if (!inode_array[i].is_allocated)
            return i;
    return -1;
}

/* find a free file-table slot (like a free file descriptor) */
int get_free_fd() {
    for (int i = 0; i < MAX_OPEN_FILES; i++)
        if (!file_table[i].is_open)
            return i;
    return -1;
}

/* ---------- vfs_create : create a new file ---------- */
int vfs_create(const char *filename, int permission) {
    if (find_inode(filename) != -1) {
        printf("Error: File '%s' already exists.\n", filename);
        return -1;
    }
    int idx = get_free_inode();
    if (idx == -1) {
        printf("Error: Inode table full.\n");
        return -1;
    }
    strcpy(inode_array[idx].filename, filename);
    inode_array[idx].inode_number = idx;
    inode_array[idx].file_size = 0;
    inode_array[idx].permission = permission;
    inode_array[idx].is_allocated = 1;
    memset(inode_array[idx].data, 0, MAX_FILE_SIZE);
    printf("File '%s' created (inode %d).\n", filename, idx);
    return idx;
}

/* ---------- vfs_open : open an existing file, returns fd ---------- */
int vfs_open(const char *filename, int mode) {
    int inode_idx = find_inode(filename);
    if (inode_idx == -1) {
        printf("Error: File '%s' not found.\n", filename);
        return -1;
    }
    if ((mode & inode_array[inode_idx].permission) != mode) {
        printf("Error: Permission denied for '%s'.\n", filename);
        return -1;
    }
    int fd = get_free_fd();
    if (fd == -1) {
        printf("Error: Too many open files.\n");
        return -1;
    }
    file_table[fd].inode_number = inode_idx;
    file_table[fd].read_offset = 0;
    file_table[fd].write_offset = 0;
    file_table[fd].mode = mode;
    file_table[fd].is_open = 1;
    printf("File '%s' opened (fd %d).\n", filename, fd);
    return fd;
}

/* ---------- vfs_write : write data through an open fd ---------- */
int vfs_write(int fd, const char *buf) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_table[fd].is_open) {
        printf("Error: Invalid file descriptor.\n");
        return -1;
    }
    if (!(file_table[fd].mode & PERM_WRITE)) {
        printf("Error: File not opened for writing.\n");
        return -1;
    }
    int inode_idx = file_table[fd].inode_number;
    int offset = file_table[fd].write_offset;
    int len = strlen(buf);

    if (offset + len >= MAX_FILE_SIZE) {
        printf("Error: Write exceeds max file size.\n");
        return -1;
    }
    memcpy(inode_array[inode_idx].data + offset, buf, len);
    file_table[fd].write_offset += len;
    inode_array[inode_idx].file_size = file_table[fd].write_offset;
    printf("Wrote %d bytes to fd %d.\n", len, fd);
    return len;
}

/* ---------- vfs_read : read data through an open fd ---------- */
int vfs_read(int fd, char *buf, int nbytes) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_table[fd].is_open) {
        printf("Error: Invalid file descriptor.\n");
        return -1;
    }
    if (!(file_table[fd].mode & PERM_READ)) {
        printf("Error: File not opened for reading.\n");
        return -1;
    }
    int inode_idx = file_table[fd].inode_number;
    int offset = file_table[fd].read_offset;
    int remaining = inode_array[inode_idx].file_size - offset;
    if (remaining <= 0) return 0;

    int to_read = (nbytes < remaining) ? nbytes : remaining;
    memcpy(buf, inode_array[inode_idx].data + offset, to_read);
    buf[to_read] = '\0';
    file_table[fd].read_offset += to_read;
    return to_read;
}

/* ---------- vfs_lseek : reposition offset (like lseek syscall) ---------- */
int vfs_lseek(int fd, int offset, int whence) {
    /* whence: 0 = SEEK_SET, 1 = SEEK_CUR */
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_table[fd].is_open) {
        printf("Error: Invalid file descriptor.\n");
        return -1;
    }
    if (whence == 0)
        file_table[fd].read_offset = file_table[fd].write_offset = offset;
    else
        file_table[fd].read_offset += offset;
    printf("Offset repositioned for fd %d.\n", fd);
    return 0;
}

/* ---------- vfs_close : close an open fd ---------- */
int vfs_close(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_table[fd].is_open) {
        printf("Error: Invalid file descriptor.\n");
        return -1;
    }
    file_table[fd].is_open = 0;
    printf("fd %d closed.\n", fd);
    return 0;
}

/* ---------- vfs_delete : remove a file entirely ---------- */
int vfs_delete(const char *filename) {
    int idx = find_inode(filename);
    if (idx == -1) {
        printf("Error: File '%s' not found.\n", filename);
        return -1;
    }
    inode_array[idx].is_allocated = 0;
    printf("File '%s' deleted.\n", filename);
    return 0;
}

/* ---------- vfs_ls : list all files ---------- */
void vfs_ls() {
    printf("%-20s %-10s %-10s\n", "FILENAME", "INODE", "SIZE(B)");
    for (int i = 0; i < MAX_FILES; i++) {
        if (inode_array[i].is_allocated)
            printf("%-20s %-10d %-10d\n", inode_array[i].filename,
                   inode_array[i].inode_number, inode_array[i].file_size);
    }
}

/* ---------- vfs_stat : show detailed metadata for one file ---------- */
void vfs_stat(const char *filename) {
    int idx = find_inode(filename);
    if (idx == -1) {
        printf("Error: File '%s' not found.\n", filename);
        return;
    }
    printf("Filename   : %s\n", inode_array[idx].filename);
    printf("Inode No.  : %d\n", inode_array[idx].inode_number);
    printf("Size       : %d bytes\n", inode_array[idx].file_size);
    printf("Permission : %d (1=R,2=W,3=RW)\n", inode_array[idx].permission);
}

/* ---------- Simple shell loop ---------- */
void print_help() {
    printf("Available commands:\n");
    printf("  create <filename> <perm 1|2|3>\n");
    printf("  open <filename> <mode 1|2|3>\n");
    printf("  write <fd> <text>\n");
    printf("  read <fd> <nbytes>\n");
    printf("  close <fd>\n");
    printf("  delete <filename>\n");
    printf("  ls\n");
    printf("  stat <filename>\n");
    printf("  help\n");
    printf("  exit\n");
}

int main() {
    vfs_init();
    char line[256];
    char cmd[32], arg1[64], arg2[512];

    printf("=== CVFS: Customised Virtual File System ===\n");
    printf("Type 'help' for a list of commands.\n");

    while (1) {
        printf("cvfs> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) == 0) continue;

        arg1[0] = arg2[0] = '\0';
        sscanf(line, "%31s %63s %[^\n]", cmd, arg1, arg2);

        if (strcmp(cmd, "create") == 0) {
            vfs_create(arg1, atoi(arg2));
        } else if (strcmp(cmd, "open") == 0) {
            vfs_open(arg1, atoi(arg2));
        } else if (strcmp(cmd, "write") == 0) {
            vfs_write(atoi(arg1), arg2);
        } else if (strcmp(cmd, "read") == 0) {
            char buf[MAX_FILE_SIZE];
            int n = vfs_read(atoi(arg1), buf, atoi(arg2));
            if (n > 0) printf("Data: %s\n", buf);
        } else if (strcmp(cmd, "close") == 0) {
            vfs_close(atoi(arg1));
        } else if (strcmp(cmd, "delete") == 0) {
            vfs_delete(arg1);
        } else if (strcmp(cmd, "ls") == 0) {
            vfs_ls();
        } else if (strcmp(cmd, "stat") == 0) {
            vfs_stat(arg1);
        } else if (strcmp(cmd, "help") == 0) {
            print_help();
        } else if (strcmp(cmd, "exit") == 0) {
            printf("Exiting CVFS. Goodbye!\n");
            break;
        } else {
            printf("Unknown command. Type 'help'.\n");
        }
    }
    return 0;
}
