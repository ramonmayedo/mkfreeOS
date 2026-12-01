# Kernel Object Model

Everything in mkfreeOS that can be opened, used, or passed between kernel and userspace is an **object**. Objects follow a consistent interface hierarchy rooted in `IDevice` and `IProcessHandleObject`.

---

## The two root contracts

### IDevice — kernel-side identity

**File:** `src/kernel/contracts/IDevice.h`

Every hardware unit, virtual device, filesystem, socket, and bus entry is an `IDevice`. It provides identity and interface discovery.

```cpp
class IDevice {
public:
    virtual const char* getName()  = 0;   // "disk0", "keyboard0", "pci0", …
    virtual const char* getClass() = 0;   // "block", "input", "bus", "video", …
    virtual void* queryInterface(u32 iid) = 0;
    virtual ~IDevice() {}
};
```

`queryInterface(iid)` is the discovery mechanism. Callers pass an interface ID constant and receive a typed pointer if the device supports it, or `nullptr` if not. This is how drivers match devices without casting blindly.

**Example:**
```cpp
// Driver trying to match a PS/2 keyboard
void* iface = dev->queryInterface(IID_PS2_KEYBOARD);
if (!iface) return false;    // not a PS/2 keyboard, skip
PS2KeyboardDevice* kbd = (PS2KeyboardDevice*) iface;
```

---

### IProcessHandleObject — userspace handle

**File:** `src/kernel/contracts/IProcessHandleObject.h`

When a process opens a device, file, or socket, the kernel wraps it in an `IProcessHandleObject` and stores it in the process's handle table. The fd returned to userspace is just the index into that table.

```cpp
class IProcessHandleObject {
public:
    virtual int  read (u8* buf, u32 len) = 0;
    virtual int  write(const u8* buf, u32 len) = 0;
    virtual int  seek (s32 offset, u32 whence) = 0;
    virtual int  ioctl(u32 cmd, void* arg) = 0;
    virtual void close() = 0;
    virtual ~IProcessHandleObject() {}
};
```

A file, socket, device node, and directory listing all implement this interface. From userspace they are indistinguishable — read/write/ioctl work on all of them.

---

## Object lifetime and the handle table

```
Process opens "a/system/bin/init.elf"
  → VFS returns File* (implements IProcessHandleObject)
    → ProcessHandleTable::add(file*) → fd = 3
      → userspace receives 3

Process calls read(3, buf, 512)
  → syscall dispatcher
    → ProcessHandleTable::get(3) → IProcessHandleObject*
      → IProcessHandleObject::read(buf, 512)
        → (File, Socket, DeviceHandle, … all work the same way)

Process calls close(3)
  → ProcessHandleTable::remove(3)
    → IProcessHandleObject::close()
      → (cleanup: flush, unregister, free)
```

**File:** `src/kernel/core/object/ProcessHandleTable.h`

```cpp
int  add(IProcessHandleObject*);     // returns fd
IProcessHandleObject* get(int fd);
void remove(int fd);
void closeAll();                     // called on process exit
```

---

## DeviceEntry — registry identity

**File:** `src/kernel/core/device/DeviceManager.h`

When a device is published via `DeviceManager::addDevice()`, it gets a `DeviceEntry` that assigns it a class, base name, and auto-incremented index:

```cpp
struct DeviceEntry {
    const char* className;   // "block", "input", "bus", "video"
    const char* baseName;    // "disk", "keyboard", "pci", "vga"
    u32         index;       // auto-assigned: 0, 1, 2, …
    IDevice*    device;
};
// Full name: baseName + index → "disk0", "keyboard0", "vga0"
```

The full name is what appears in `dev/` paths: `dev/block/disk0`, `dev/input/keyboard0`.

---

## IDeviceExport — handle factory

**File:** `src/kernel/contracts/IDeviceExport.h`

If a device wants to be openable from userspace (e.g. `open("dev/block/disk0")`), it implements `IDeviceExport`:

```cpp
class IDeviceExport {
public:
    virtual IProcessHandleObject* createHandle(u32 flags) = 0;
};
```

`DeviceNamespace::open()` calls `queryInterface(IID_DEVICE_EXPORT)` on the device, then calls `createHandle(flags)` to get the userspace-facing object.

---

## Object hierarchy in practice

```
IDevice
  ├─ IBusDevice          buses (PCI, IDE controller)
  │   ├─ IPciDevice      PCI-specific: vendorId, deviceId, BARs
  │   └─ IIdeDevice      IDE-specific: channel, slot, type
  ├─ IBlockDevice        block storage: read/write sectors
  ├─ IVideoDevice        framebuffer: setMode, getFramebuffer
  ├─ IInputDevice        keyboard/mouse: event polling
  └─ IFileSystem         FAT32, ISO9660: open, create, mkdir

IProcessHandleObject
  ├─ File                FAT32 file read/write/seek
  ├─ DirectoryObject     directory listing (read returns entries)
  ├─ SocketHandle        AF_LOCAL socket
  ├─ DeviceHandle        generic device ioctl wrapper
  └─ ConsoleObject       terminal I/O
```

---

## Adding a new object type

1. Define the kernel-side interface (`IMyDevice : public IDevice`) in `src/kernel/contracts/`.
2. Assign it an interface ID constant (`IID_MY_DEVICE`).
3. Implement `IDevice::queryInterface()` to return `this` when asked for `IID_MY_DEVICE`.
4. If userspace needs to open it: implement `IDeviceExport::createHandle()` returning an `IProcessHandleObject` subclass.
5. Publish via `DeviceManager::addDevice()` — auto-discovery fires immediately.
