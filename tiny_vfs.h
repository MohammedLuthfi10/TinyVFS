#ifndef TINY_VFS_H
#define TINY_VFS_H

#include <stddef.h>
#include <stdint.h>

// Error Codes
typedef enum {
    VFS_OK = 0,
    VFS_ERR_NOT_FOUND = -1,
    VFS_ERR_NO_MOUNT = -2,
    VFS_ERR_INVALID_ARG = -3,
    VFS_ERR_INTERNAL = -4
} VFS_Error_t;

// Forward declaration for the file handle
typedef struct VFS_File_t VFS_File_t;

// Driver Interface
typedef struct {
    // Open a file. Returns a driver-specific handle (void*) or NULL on failure.
    void* (*open)(const char* path, int mode);
    
    // Write to a file. Returns number of bytes written or negative error code.
    int (*write)(void* file_handle, const void* data, int len);
    
    // Read from a file. Returns number of bytes read or negative error code.
    int (*read)(void* file_handle, void* data, int len);
    
    // Close a file. Returns 0 on success, negative on error.
    int (*close)(void* file_handle);
    
    // Get file size. Returns size in bytes or negative on error.
    int (*size)(void* file_handle);
} VFS_Driver_t;

// Public API

/**
 * @brief Mounts a driver to a specific path prefix.
 * 
 * @param mount_point The path prefix (e.g., "/sd", "/flash").
 * @param driver Pointer to the driver interface structure.
 * @return VFS_OK on success, or an error code.
 */
VFS_Error_t VFS_Mount(const char* mount_point, VFS_Driver_t* driver);

/**
 * @brief Opens a file using the Virtual File System.
 * 
 * @param path Full path to the file (e.g., "/sd/log.txt").
 * @param mode Open mode (driver specific, usually 0 for read, 1 for write, etc.).
 * @return Pointer to VFS_File_t on success, NULL on failure.
 */
VFS_File_t* VFS_Open(const char* path, int mode);

/**
 * @brief Writes data to an open file.
 * 
 * @param f Pointer to the file handle.
 * @param data Pointer to the data to write.
 * @param len Number of bytes to write.
 * @return Number of bytes written, or negative error code.
 */
int VFS_Write(VFS_File_t* f, const void* data, int len);

/**
 * @brief Reads data from an open file.
 * 
 * @param f Pointer to the file handle.
 * @param data Buffer to store read data.
 * @param len Number of bytes to read.
 * @return Number of bytes read, or negative error code.
 */
int VFS_Read(VFS_File_t* f, void* data, int len);

/**
 * @brief Closes an open file.
 * 
 * @param f Pointer to the file handle.
 * @return VFS_OK on success, or negative error code.
 */
int VFS_Close(VFS_File_t* f);

/**
 * @brief Gets the size of an open file.
 * 
 * @param f Pointer to the file handle.
 * @return Size in bytes, or negative error code.
 */
int VFS_Size(VFS_File_t* f);

#endif // TINY_VFS_H
