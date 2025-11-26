#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#endif

#include "tiny_vfs.h"

// --- Mock Driver Helpers ---
void ensure_directory(const char* path) {
    struct stat st = {0};
    if (stat(path, &st) == -1) {
        mkdir(path, 0700);
    }
}

// --- Disk Driver Implementation ---
// Maps paths to ./storage_disk/<path>

void* disk_open(const char* path, int mode) {
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "./storage_disk%s", path);
    
    const char* mode_str = "rb";
    if (mode == 1) mode_str = "wb"; // Simple mapping: 0=read, 1=write
    
    printf("[DiskDriver] Opening real file: %s with mode %s\n", full_path, mode_str);
    return fopen(full_path, mode_str);
}

int disk_write(void* file_handle, const void* data, int len) {
    return fwrite(data, 1, len, (FILE*)file_handle);
}

int disk_read(void* file_handle, void* data, int len) {
    return fread(data, 1, len, (FILE*)file_handle);
}

int disk_close(void* file_handle) {
    return fclose((FILE*)file_handle);
}

int disk_size(void* file_handle) {
    FILE* f = (FILE*)file_handle;
    long curr = ftell(f);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, curr, SEEK_SET);
    return (int)sz;
}

VFS_Driver_t disk_driver = {
    .open = disk_open,
    .write = disk_write,
    .read = disk_read,
    .close = disk_close,
    .size = disk_size
};

// --- RAM Driver Implementation ---
// Maps paths to ./storage_ram/<path> (Simulating RAM by just using another folder for this test)

void* ram_open(const char* path, int mode) {
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "./storage_ram%s", path);
    
    const char* mode_str = "rb";
    if (mode == 1) mode_str = "wb";
    
    printf("[RamDriver] Opening real file: %s with mode %s\n", full_path, mode_str);
    return fopen(full_path, mode_str);
}

int ram_write(void* file_handle, const void* data, int len) {
    return fwrite(data, 1, len, (FILE*)file_handle);
}

int ram_read(void* file_handle, void* data, int len) {
    return fread(data, 1, len, (FILE*)file_handle);
}

int ram_close(void* file_handle) {
    return fclose((FILE*)file_handle);
}

int ram_size(void* file_handle) {
    FILE* f = (FILE*)file_handle;
    long curr = ftell(f);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, curr, SEEK_SET);
    return (int)sz;
}

VFS_Driver_t ram_driver = {
    .open = ram_open,
    .write = ram_write,
    .read = ram_read,
    .close = ram_close,
    .size = ram_size
};

// --- Test Harness ---

int main() {
    printf("--- TinyVFS Test Harness ---\n");

    // 1. Setup Environment
    ensure_directory("./storage_disk");
    ensure_directory("./storage_ram");

    // 2. Mount Drivers
    if (VFS_Mount("/disk", &disk_driver) != VFS_OK) {
        printf("Failed to mount /disk\n");
        return 1;
    }
    if (VFS_Mount("/mem", &ram_driver) != VFS_OK) {
        printf("Failed to mount /mem\n");
        return 1;
    }

    // 3. Test Write to Disk
    printf("\n[Test] Writing to /disk/log.txt\n");
    VFS_File_t* f1 = VFS_Open("/disk/log.txt", 1); // Write mode
    if (f1) {
        const char* msg = "Hello from Disk!";
        VFS_Write(f1, msg, strlen(msg));
        VFS_Close(f1);
        printf("Write success.\n");
    } else {
        printf("Failed to open /disk/log.txt\n");
    }

    // 4. Test Write to RAM
    printf("\n[Test] Writing to /mem/temp.dat\n");
    VFS_File_t* f2 = VFS_Open("/mem/temp.dat", 1); // Write mode
    if (f2) {
        const char* msg = "Hello from RAM!";
        VFS_Write(f2, msg, strlen(msg));
        VFS_Close(f2);
        printf("Write success.\n");
    } else {
        printf("Failed to open /mem/temp.dat\n");
    }

    // 5. Verify Disk Content
    printf("\n[Test] Reading back /disk/log.txt\n");
    f1 = VFS_Open("/disk/log.txt", 0); // Read mode
    if (f1) {
        char buf[64] = {0};
        VFS_Read(f1, buf, sizeof(buf) - 1);
        printf("Read content: '%s'\n", buf);
        VFS_Close(f1);
        if (strcmp(buf, "Hello from Disk!") == 0) {
            printf("VERIFICATION PASSED: Disk content matches.\n");
        } else {
            printf("VERIFICATION FAILED: Content mismatch.\n");
        }
    } else {
        printf("Failed to open /disk/log.txt for reading\n");
    }

    // 6. Verify RAM Content
    printf("\n[Test] Reading back /mem/temp.dat\n");
    f2 = VFS_Open("/mem/temp.dat", 0); // Read mode
    if (f2) {
        char buf[64] = {0};
        VFS_Read(f2, buf, sizeof(buf) - 1);
        printf("Read content: '%s'\n", buf);
        VFS_Close(f2);
        if (strcmp(buf, "Hello from RAM!") == 0) {
            printf("VERIFICATION PASSED: RAM content matches.\n");
        } else {
            printf("VERIFICATION FAILED: Content mismatch.\n");
        }
    } else {
        printf("Failed to open /mem/temp.dat for reading\n");
    }

    return 0;
}
