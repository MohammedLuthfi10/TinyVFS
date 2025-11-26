# TinyVFS - Beginner's Guide

Welcome to **TinyVFS**! This is a small library that helps your C program talk to different storage devices (like SD cards or Flash memory) using a single, simple set of commands.

## 1. What is this?
Imagine you have a house with different rooms.
- **Kitchen**: Where you cook food.
- **Bedroom**: Where you sleep.

If you want to "do something," you need to know *where* to go.
- "Go to **Kitchen** and Cook"
- "Go to **Bedroom** and Sleep"

**TinyVFS** is like a hallway router. You tell it: "Write to `/sd/log.txt`".
It looks at the `/sd` part, realizes that means "SD Card", and sends your data there.

## 2. Architecture Diagram
Here is how the data flows from your application down to the actual hardware.

```ascii
+---------------------+
|   Your Application  |  <-- You write code here
| (main.c / app_task) |      e.g., VFS_Write(f, "Hello", 5);
+----------+----------+
           |
           v
+---------------------+
|      TinyVFS        |  <-- The Router (tiny_vfs.c)
|   (Routing Logic)   |      1. Looks at path: "/sd/log.txt"
+----------+----------+      2. Sees prefix "/sd"
           |                 3. Sends to SD Driver
           |
      +----+----+-----------------------+
      |         |                       |
      v         v                       v
+----------+ +----------+          +----------+
|  SD Card | | SPI Flash|          |  Mock    |
|  Driver  | |  Driver  |          |  Driver  |
+----------+ +----------+          +----------+
      |           |                       |
      v           v                       v
 [Hardware]   [Hardware]             [Folder]
```

## 3. How it Works (The "Routing")

1.  **Mounting**: First, we tell TinyVFS which driver handles which path.
    ```c
    // "Hey VFS, anything starting with /disk goes to the DiskDriver"
    VFS_Mount("/disk", &disk_driver);
    ```

2.  **Opening**: When you open a file, VFS checks the list.
    - You ask: `VFS_Open("/disk/my_file.txt", ...)`
    - VFS sees `/disk` matches.
    - VFS strips `/disk` and asks the DiskDriver to open `/my_file.txt`.

## 4. Driver Implementation Guide
Want to add support for a new chip (e.g., a new SPI Flash chip)? You just need to create a "Driver" struct.

**Step 1: Write the Functions**
Write 5 C functions that talk to your specific hardware.
```c
// Example for a new Flash chip
void* my_flash_open(const char* path, int mode) { ... }
int   my_flash_write(void* h, const void* data, int len) { ... }
int   my_flash_read(void* h, void* data, int len) { ... }
int   my_flash_close(void* h) { ... }
int   my_flash_size(void* h) { ... }
```

**Step 2: Bundle them into a Struct**
```c
VFS_Driver_t my_flash_driver = {
    .open = my_flash_open,
    .write = my_flash_write,
    .read = my_flash_read,
    .close = my_flash_close,
    .size = my_flash_size
};
```

**Step 3: Mount it!**
```c
VFS_Mount("/flash", &my_flash_driver);
```

Now, any file operation starting with `/flash` will automatically use your new functions!

## 5. Running the Test
We included a `main.c` that simulates this on your computer.
1.  It creates two folders: `storage_disk` and `storage_ram`.
2.  It mounts `/disk` to the first one and `/mem` to the second.
3.  It writes files and reads them back to prove it works.

**To run it:**
```bash
gcc main.c tiny_vfs.c -o tiny_vfs_test
./tiny_vfs_test
```
