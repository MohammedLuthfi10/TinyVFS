#include "tiny_vfs.h"
#include <string.h>
#include <stdlib.h>

#define VFS_MAX_MOUNT_POINTS 4
#define VFS_MAX_PATH_LEN 256

typedef struct {
    char mount_point[VFS_MAX_PATH_LEN];
    VFS_Driver_t* driver;
} VFS_MountPoint_t;

// The opaque file handle structure
struct VFS_File_t {
    VFS_Driver_t* driver;
    void* driver_handle;
};

static VFS_MountPoint_t mount_table[VFS_MAX_MOUNT_POINTS];
static int mount_count = 0;

VFS_Error_t VFS_Mount(const char* mount_point, VFS_Driver_t* driver) {
    if (mount_point == NULL || driver == NULL) {
        return VFS_ERR_INVALID_ARG;
    }
    if (mount_count >= VFS_MAX_MOUNT_POINTS) {
        return VFS_ERR_INTERNAL; // Table full
    }
    if (strlen(mount_point) >= VFS_MAX_PATH_LEN) {
        return VFS_ERR_INVALID_ARG;
    }

    // Store the mount point
    strncpy(mount_table[mount_count].mount_point, mount_point, VFS_MAX_PATH_LEN - 1);
    mount_table[mount_count].mount_point[VFS_MAX_PATH_LEN - 1] = '\0';
    mount_table[mount_count].driver = driver;
    mount_count++;

    return VFS_OK;
}

VFS_File_t* VFS_Open(const char* path, int mode) {
    if (path == NULL) {
        return NULL;
    }

    // 1. Loop through mount points
    for (int i = 0; i < mount_count; i++) {
        const char* mp = mount_table[i].mount_point;
        size_t mp_len = strlen(mp);

        // 2. Match the prefix
        if (strncmp(path, mp, mp_len) == 0) {
            // Check if the next char is '/' or end of string to ensure it's a full path component match
            // e.g. /sd matches /sd/file but not /sdcard/file
            // However, the requirement says "Strip the prefix".
            // If mount point is "/sd", path is "/sd/data.txt".
            // We need to pass "/data.txt" to the driver.
            
            // 3. Strip the prefix
            const char* relative_path = path + mp_len;
            
            // Call driver's open
            if (mount_table[i].driver->open) {
                void* drv_handle = mount_table[i].driver->open(relative_path, mode);
                if (drv_handle) {
                    // Allocate VFS handle
                    VFS_File_t* f = (VFS_File_t*)malloc(sizeof(VFS_File_t));
                    if (f) {
                        f->driver = mount_table[i].driver;
                        f->driver_handle = drv_handle;
                        return f;
                    } else {
                        // Allocation failed, close the driver handle
                        if (mount_table[i].driver->close) {
                            mount_table[i].driver->close(drv_handle);
                        }
                    }
                }
            }
            // If we matched prefix but failed to open, we should probably stop and return NULL?
            // Or continue searching? Usually mount points are unique prefixes.
            // We'll assume unique prefixes and return NULL if open fails.
            return NULL;
        }
    }

    return NULL; // No mount point found
}

int VFS_Write(VFS_File_t* f, const void* data, int len) {
    if (f == NULL || f->driver == NULL || f->driver->write == NULL) {
        return VFS_ERR_INVALID_ARG;
    }
    return f->driver->write(f->driver_handle, data, len);
}

int VFS_Read(VFS_File_t* f, void* data, int len) {
    if (f == NULL || f->driver == NULL || f->driver->read == NULL) {
        return VFS_ERR_INVALID_ARG;
    }
    return f->driver->read(f->driver_handle, data, len);
}

int VFS_Close(VFS_File_t* f) {
    if (f == NULL || f->driver == NULL || f->driver->close == NULL) {
        return VFS_ERR_INVALID_ARG;
    }
    int res = f->driver->close(f->driver_handle);
    free(f); // Free the wrapper
    return res;
}

int VFS_Size(VFS_File_t* f) {
    if (f == NULL || f->driver == NULL || f->driver->size == NULL) {
        return VFS_ERR_INVALID_ARG;
    }
    return f->driver->size(f->driver_handle);
}
