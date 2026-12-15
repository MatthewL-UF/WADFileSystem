# WADFileSystem

WAD-Based Userspace Filesystem | C++, Linux, FUSE, POSIX

- Developed a custom userspace filesystem using C++ and the FUSE API to mount and interact with WAD (game archive) files as standard directory structures.
- Implemented a WAD parsing library to interpret file headers, descriptors, and data lumps, dynamically organizing files and directories based on archive metadata.
- Built file and directory read/write functionality, including creating new files and directories, reading file contents, and modifying archive data.
- Implemented FUSE filesystem callbacks for file attributes, directory navigation, file creation, and read/write operations.
- Used POSIX system calls for low-level file I/O and ensured filesystem modifications persisted across mount and unmount operations.
