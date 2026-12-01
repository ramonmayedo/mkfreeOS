# Devices in the VFS

Every device published through `DeviceManager` can optionally appear as an openable path under `dev/`. This document explains the two interfaces that make a device visible and openable, and traces the full call path from `open("dev/block/disk0")` to a live file descriptor.

---

## Two interfaces to implement

### IDeviceExport — VFS name and class

**File:** `src/kernel/contracts/devices/IDeviceExport.h`

```cpp
class IDeviceExport {
public:
    virtual ~IDeviceExport() {}
    virtual const char* getClassName() = 0;  // "block", "input", "video", "console"
    virtual const char* getName()      = 0;  // base name without index: "disk", "keyboard"
};
```

When `DeviceManager::addDevice()` is called, it checks whether the device implements `IDeviceExport` via `queryInterface(IID_DEVICE_EXPORT)`. If it does, the device gets a `DeviceEntry` with an auto-incremented index and becomes listed under `dev/<className>/<name><index>`.

A device that does not implement `IDeviceExport` is registered internally but invisible in the VFS.

---

### IProcessHandleProvider — userspace handle factory

**File:** `src/kernel/contracts/devices/IProcessHandleProvider.h`

```cpp
class IProcessHandleProvider {
public:
    virtual ~IProcessHandleProvider() {}
    virtual IProcessHandleObject* createHandle() = 0;
};
```

When a process calls `open("dev/block/disk0")`, `DeviceManager` calls `queryInterface(IID_HANDLE_PROVIDER)` and then `createHandle()` to get the `IProcessHandleObject` that is inserted into the process's handle table.

A device can implement `IDeviceExport` without `IProcessHandleProvider` — it will appear in `dev/` directory listings but cannot be opened for I/O.

---

## DeviceEntry naming

```cpp
struct DeviceEntry {
    const char* className;   // "block"
    const char* baseName;    // "disk"
    u32         index;       // auto-assigned: 0, 1, 2, …
    IDevice*    device;
};
// Full VFS path: dev/<className>/<baseName><index>
//   → dev/block/disk0, dev/block/disk1, dev/input/keyboard0
```

Index assignment is per family (same `className` + `baseName`). The first `IdeDiskDevice` published gets `disk0`; the second gets `disk1`.

---

## Example: IdeDiskDevice

**File:** `src/kernel/drivers/storage/ide/IdeDiskDevice.h`

```cpp
class IdeDiskDevice : public IDevice,
                      public IDeviceExport,
                      public IBlockDevice,
                      public IProcessHandleProvider
{
public:
    // IDevice
    void* queryInterface(u32 iid) override;

    // IDeviceExport
    const char* getClassName() override { return "block"; }
    const char* getName()      override { return "disk"; }

    // IProcessHandleProvider
    IProcessHandleObject* createHandle() override;

    // IBlockDevice
    int readBlock (u64 lba, u32 count, char* buffer) override;
    int writeBlock(u64 lba, u32 count, char* buffer) override;
    u32 getBlockSize() override;
};

void* IdeDiskDevice::queryInterface(u32 iid) {
    if (iid == IID_BLOCK)           return static_cast<IBlockDevice*>(this);
    if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return nullptr;
}
```

---

## Example: BochsVgaDevice

**File:** `src/kernel/drivers/video/bochs/BochsVgaDevice.h`

```cpp
class BochsVgaDevice : public IDevice,
                       public IVideoDevice,
                       public IDeviceExport,
                       public IProcessHandleProvider
{
public:
    const char* getClassName() override { return "video"; }
    const char* getName()      override { return "pci-bxvga"; }

    IProcessHandleObject* createHandle() override;
    // …
};
```

Appears at `dev/video/pci-bxvga0`.

---

## VFS namespace chain

**Files:** `src/kernel/core/vfs/VirtualFileSystem.h`, `RootNamespace.h`, `src/kernel/core/device/DeviceNamespace.h`

```
VirtualFileSystem
  └─ RootNamespace
       ├─ VolumeMount  "a/"   → FAT32 filesystem
       ├─ DeviceNamespace "dev/"
       ├─ ProcessNamespace "proc/"
       └─ SysNamespace "sys/"
```

`RootNamespace` splits the first path segment and delegates to the matching mount:

```
open("dev/block/disk0")
  → RootNamespace splits "dev" → delegates to DeviceNamespace
      → DeviceNamespace splits "block" / "disk0"
          → DeviceManager::getDevice("block", "disk0")
              → DeviceManager::createHandle(device)
                  → device->queryInterface(IID_HANDLE_PROVIDER)
                      → IProcessHandleProvider::createHandle()
                          → returns IProcessHandleObject* (e.g. DiskHandle)
```

---

## Full open() call path

```
Userspace: open("dev/block/disk0", FILE_R)
  → syscall sysFileSystem / OPEN_FILE
      → SystemCall handler
          → VirtualFileSystem::openAsHandle("dev/block/disk0", FILE_R)
              → RootNamespace::open("dev/block/disk0", FILE_R)
                  → DeviceNamespace::open("block/disk0", FILE_R)
                      → DeviceManager::getDevice("block", "disk0")
                          → DeviceManager::createHandle(ideDiskDevice)
                              → queryInterface(IID_HANDLE_PROVIDER) → IProcessHandleProvider*
                              → createHandle() → DiskHandle* (IProcessHandleObject)
                      → returns DiskHandle*
              → returns DiskHandle*
          → ProcessHandleTable::add(DiskHandle*) → fd = 3
      → returns 3 to userspace
```

---

## DeviceNamespace paths

**File:** `src/kernel/core/device/DeviceNamespace.h`

`DeviceNamespace::open()` handles five path forms:

| Path | Returns |
|---|---|
| `""` | Directory listing of all device classes |
| `"block/"` | Directory listing of all block devices |
| `"block/disk0"` | `IProcessHandleObject*` via `createHandle()` |
| `"block/disk0/"` | Directory listing of sub-resources of disk0 |
| `"block/disk0/info"` | Info handle (device metadata as text) |

---

## Making your device openable — checklist

1. Implement `IDeviceExport` on your device class and return a class and base name from `getClassName()` / `getName()`.
2. Implement `IProcessHandleProvider` and write `createHandle()` to return an `IProcessHandleObject` subclass.
3. Return both interface pointers from `queryInterface()`:
   ```cpp
   if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
   if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
   ```
4. Publish the device via `dm->addDevice(this)` — `DeviceManager` auto-assigns the index and registers it in the `dev/` namespace.

No VFS or namespace code needs to change. The namespace discovery is fully automatic.

---

## IProcessHandleObject — the handle contract

**File:** `src/kernel/contracts/IProcessHandleObject.h`

Every object returned by `createHandle()` must implement:

```cpp
class IProcessHandleObject {
public:
    virtual int  read (u8* buf, u32 len)        = 0;
    virtual int  write(const u8* buf, u32 len)  = 0;
    virtual int  seek (s32 offset, u32 whence)  = 0;
    virtual int  ioctl(u32 cmd, void* arg)       = 0;
    virtual void close()                         = 0;
};
```

Implement only what makes sense for your device. Return `-1` or `0` for unsupported operations (`seek` on a keyboard, `write` on a read-only sensor, etc.).
