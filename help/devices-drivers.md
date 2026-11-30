# Devices and Drivers

The device subsystem uses a publish-subscribe model. Buses discover hardware and publish raw devices. Drivers subscribe and match devices they can handle, then publish functional devices. The chain can repeat across multiple layers.

**Files:** `src/kernel/core/device/`, `src/kernel/drivers/`

---

## DeviceManager

**File:** `src/kernel/core/device/DeviceManager.h`

Central device registry and notification hub.

```cpp
void addDevice(IDevice*);                   // publish + broadcast to subscribers
void subscribe(IDeviceSubscriber*);         // register a driver
IProcessHandleObject* createHandle(IDevice*, u32 flags);
```

**Snapshot-notify pattern:** The subscriber list is copied under lock, then notifications are sent outside the lock. This prevents deadlocks if a notified subscriber calls `addDevice()` during its `onDevice()` callback.

**Two-mode concurrency:** No locking during boot (single-threaded). `SpinlockIrq` activates after `enableConcurrency()`.

### DeviceEntry naming

Devices get auto-numbered names within their category:

```
class "block", base "disk" → disk0, disk1, disk2, …
class "bus",   base "pci"  → pci0
class "input", base "keyboard" → keyboard0
class "video", base "vga"  → vga0
```

---

## IDeviceSubscriber — driver contract

```cpp
class IDeviceSubscriber {
    virtual bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) = 0;
};
```

A driver's `onDevice()` returns `true` if it claimed the device. Typical pattern:

```cpp
bool MyDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IMyDeviceType* typed = (IMyDeviceType*) dev->queryInterface(IID_MY_DEVICE);
    if (!typed) return false;
    if (typed->getType() != MY_TYPE) return false;

    MyFunctionalDevice* fd = new MyFunctionalDevice(typed, dm);
    dm->addDevice(fd);
    return true;
}
```

---

## BusManager

**File:** `src/kernel/core/device/BusManager.h`

Subscribes to `DeviceManager` and filters for `IBus` implementations. `scanBuses()` triggers `bus->scan(deviceManager)` on each discovered bus.

```cpp
void initialize(IDeviceManagerPublic*);
void scanBuses();
```

---

## Bus contracts

### IBus

```cpp
class IBus {
    virtual void scan(IDeviceManagerPublic* dm) = 0;
};
```

Implementations call `dm->addDevice()` for each hardware unit found.

### IPciBus / IPciDevice

```cpp
class IPciDevice : public IBusDevice {
    virtual u16  getVendorId()  = 0;
    virtual u16  getDeviceId()  = 0;
    virtual u32  getClassCode() = 0;
    virtual void* getResource(int index) = 0;      // BAR address
    virtual u32   getResourceSize(int index) = 0;  // BAR size
};
```

---

## PCI bus

**File:** `src/kernel/drivers/bus/pci/Pci.h`

Enumerates the PCI configuration space using I/O ports `0xCF8` (address) and `0xCFC` (data).

Publishes one `PciDevice*` per slot with a valid vendor ID. Drivers match by `vendorId + deviceId` or `classCode`.

---

## IDE controller

**File:** `src/kernel/drivers/bus/ide/IdeController.h`

Probes 2 channels × 2 slots = 4 raw IDE device slots. Publishes `IdeDevice*` for each slot that responds to an IDENTIFY command.

ATA drives are matched by `IdeDiskDriver` → publishes `IdeDiskDevice` (implements `IBlockDevice`).

---

## Storage driver chain

```
IdeController::scan()
  → IdeDevice (raw slot, ATA or ATAPI)
    → IdeDiskDriver::onDevice()           // matches ATA type
       → IdeDiskDevice (IBlockDevice)
         → BlockManager::onDevice()
            → BlockCacheDevice wrapper (read cache)
              → PartitionManager::onDevice()
                 → reads MBR (sector 0)
                 → publishes Partition per entry
                   → FsManager::onDevice()
                      → probes FAT32 BPB
                        → FatFileSystem
                          → VolumeManager::mount()
                             → VolumeMount "a" in VFS
```

---

## Input drivers

**File:** `src/kernel/drivers/ps2/`

`PS2KeyboardDriver` and `PS2MouseDriver` subscribe to `DeviceManager`. On match, they register an IRQ handler:

```
PS2Controller::scan() → PS2KeyboardDevice + PS2MouseDevice
  → PS2KeyboardDriver::onDevice()
     → registers IRQ 1 handler
     → publishes KeyboardDevice (IInputDevice)
       → InputManager::onDevice()
          → routes key events to focused process
```

---

## Video drivers

**File:** `src/kernel/drivers/video/`

- `VgaDriver` — standard VGA (text modes, mode 320×200×256).
- `BxVgaDriver` — Bochs VBE extension for arbitrary resolutions.

Both publish a `VideoDevice` (implements `IVideoDevice`) consumed by `VideoManager`. The active video device exposes a framebuffer that the CPU renderer (`CpuRenderer`) draws to.

---

## Device registration sequence (boot)

```
installDrivers(dm):
  dm->subscribe(new IdeDiskDriver)
  dm->subscribe(new PS2KeyboardDriver)
  dm->subscribe(new PS2MouseDriver)
  dm->subscribe(new BxVgaDriver)
  dm->subscribe(new BlockManager)
  dm->subscribe(new PartitionManager)
  dm->subscribe(new FsManager)
  dm->subscribe(new VideoManager)
  dm->subscribe(new InputManager)

installPlatformDevices(dm):
  dm->addDevice(cpuDevice)       // → Clock subscribes
  dm->addDevice(pciBus)          // → BusManager marks it for scan
  dm->addDevice(ideController)   // → BusManager marks it for scan
  dm->addDevice(bochs vga)       // → BxVgaDriver matches

busManager.scanBuses()
  → pci->scan()   → publishes PCI devices
  → ide->scan()   → publishes IdeDevice entries → chain fires
```
