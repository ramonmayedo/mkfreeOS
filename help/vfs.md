# Virtual Filesystem (VFS)

**Files:** `src/kernel/core/vfs/`

---

## Overview

The VFS is a prefix-based namespace. Paths are split on the first segment (mount name) and dispatched to the matching `IVirtualMount`. Each volume letter (`a`, `b`, …) is a mount, as are virtual namespaces like `dev/` and `proc/`.

```
VirtualFileSystem
  └─ RootNamespace
       ├─ VolumeMount "a"  → FatFileSystem (disk0, partition 0)
       ├─ VolumeMount "b"  → FatFileSystem (disk0, partition 1)
       ├─ DeviceNamespace "dev" → DeviceManager
       └─ ProcNamespace "proc"  → process info
```

---

## Key classes

### VirtualFileSystem

**File:** `src/kernel/core/vfs/VirtualFileSystem.h`

Top-level facade. Owned by `KernelCore::fileSystem`.

```cpp
void  initialize();
void  addMount(IVirtualMount*);
IProcessHandleObject* openAsHandle(const char* path, u32 flags);
bool  create(const char* path);
bool  mkdir(const char* path);
bool  remove(const char* path);
bool  rename(const char* from, const char* to);
```

### RootNamespace

**File:** `src/kernel/core/vfs/RootNamespace.h`

Splits the path on the first segment and dispatches to the matching mount.

- `open("")` → lists all mounts as the root directory.
- Cross-mount `rename()` returns `false` — not supported.

### IVirtualMount

```cpp
class IVirtualMount {
    virtual const char* getName() = 0;              // mount prefix ("a", "dev", …)
    virtual IProcessHandleObject* open(const char* path, u32 flags) = 0;
    virtual bool create(const char* path) = 0;
    virtual bool mkdir(const char* path) = 0;
    virtual bool remove(const char* path) = 0;
    virtual bool rename(const char* from, const char* to) = 0;
};
```

### VolumeManager

**File:** `src/kernel/core/vfs/VolumeManager.h`

Manages up to 24 volumes (letters `a`–`x`). Each volume holds an `IFileSystem*` and a corresponding `VolumeMount` (implements `IVirtualMount`).

```cpp
bool  mount(IFileSystem* fs);             // auto-assign letter, register in VFS
bool  resolve(const char* path, ...);     // "a/file" → (fatFs, "/file")
```

---

## File open — data flow

```
VirtualFileSystem::openAsHandle("a/system/bin/init.elf", FILE_R)
  → RootNamespace::open("a/system/bin/init.elf", flags)
     → split prefix "a" → find VolumeMount "a"
        → remaining path: "/system/bin/init.elf"
           → VolumeMount::open("/system/bin/init.elf", flags)
              → FatFileSystem::open()
                 → traverse FAT directory tree
                 → return File handle (tracks cluster chain + offset)
  → ProcessHandleTable::add(handle) → returns fd
```

---

## Storage stack — full probe chain

When an IDE disk is detected, the following chain fires automatically via the device pub-sub system:

```
IDE.scan()
  → publishes IdeDevice (raw slot)
    → IdeDiskDriver.onDevice(IdeDevice)
       → publishes IdeDiskDevice (IBlockDevice)
         → BlockManager.onDevice(IdeDiskDevice)
            → wraps in BlockCacheDevice (read caching)
              → PartitionManager.onDevice(BlockCache)
                 → reads MBR partition table
                 → for each partition:
                    → FsManager.onDevice(Partition)
                       → probes FAT32 (reads BPB)
                         → publishes FatFileSystem
                            → VolumeManager.mount(FatFileSystem)
                               → auto-assigns letter ("a")
                               → creates VolumeMount "a"
                               → VirtualFileSystem::addMount("a")
```

After this chain, `a/` is a valid path prefix for all processes.

---

## FAT32

**File:** `src/kernel/fs/fat/Fat32.h`

Standard FAT32 implementation over `IBlockDevice`.

- Reads BPB to determine cluster size, FAT location, root directory sector.
- Directory traversal follows the standard 8.3 + LFN entry format.
- File reads follow the cluster chain via the FAT table.
- `FatAllocator` manages cluster allocation and free-cluster tracking.

---

## Device namespace

**File:** `src/kernel/core/device/DeviceNamespace.h`

Synthetic mount at `dev/`. Backed by `DeviceManager`. Path segments map to device categories and entries:

```
dev/
├─ bus/
│   └─ pci0, pci1, …
├─ block/
│   └─ disk0, disk1, …
├─ input/
│   └─ keyboard0, mouse0
└─ video/
    └─ vga0
```

`open("dev/block/disk0")` creates a handle via the device's `IProcessHandleProvider` factory. Listings are generated on-demand — not cached.
