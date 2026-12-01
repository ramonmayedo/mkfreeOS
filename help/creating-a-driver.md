# Creating a Driver

Drivers in mkfreeOS are plain C++ objects that implement `IDeviceSubscriber`. The kernel publishes every device it discovers to all registered subscribers; a driver inspects each device via `queryInterface()` and accepts or rejects it.

---

## The subscriber pattern

**File:** `src/kernel/contracts/managers/IDeviceSubscriber.h`

```cpp
class IDeviceSubscriber {
public:
    virtual ~IDeviceSubscriber() {}
    // Return true if you accepted the device, false if it isn't yours.
    virtual bool onDevice(IDevice* device, IDeviceManagerPublic* dm) = 0;
};
```

`onDevice()` receives:
- `device` — the raw `IDevice*` just published by another driver or platform code.
- `dm` — the `IDeviceManagerPublic*` you use to publish any new devices you create from this one.

---

## Registration

**File:** `src/kernel/init/installDrivers.cc`

```cpp
void installDrivers(IDeviceManagerPublic* dm) {
    dm->subscribe(&bxvgaDriver);
    dm->subscribe(&diskDriver);
    dm->subscribe(&ps2KeyboardDriver);
    dm->subscribe(&ps2MouseDriver);
    // …
}
```

Call `DeviceManager::subscribe()` **before** any devices are published. `installDrivers()` runs before `busManager.scanBuses()`, so all subscribers are in place before the PCI/IDE scan fires.

---

## How `queryInterface()` works

Every `IDevice` exposes a discovery method:

```cpp
class IDevice {
public:
    virtual void* queryInterface(u32 iid) = 0;
};
```

Pass an interface ID constant from `src/kernel/contracts/devices/deviceids.h`:

```cpp
enum eDeviceIID {
    IID_BLOCK           = 1,
    IID_INPUT           = 2,
    IID_VIDEO           = 3,
    IID_CPU             = 5,
    IID_RTC             = 6,
    IID_BUS             = 7,
    IID_BUS_DEVICE      = 8,
    IID_IDE_DEVICE      = 9,
    IID_HANDLE_PROVIDER = 10,
    IID_DEVICE_EXPORT   = 11,
    IID_PS2_DEVICE      = 13,
};
```

If the device supports the interface, it returns `this` (or a sub-object pointer); otherwise it returns `nullptr`. Never cast blindly — always check for `nullptr` first.

---

## Real examples

### PS/2 keyboard driver

**Files:** `src/kernel/drivers/ps2/keyboard/PS2KeyboardDriver.h/.cc`

```cpp
class PS2KeyboardDriver : public IDeviceSubscriber {
public:
    PS2KeyboardDriver(IInterruptManagerPublic* intr);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
private:
    IInterruptManagerPublic* intr;
};

bool PS2KeyboardDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IPS2Device* ps2 = (IPS2Device*) dev->queryInterface(IID_PS2_DEVICE);
    if (!ps2 || ps2->type() != Ps2DeviceType::Keyboard) return false;

    PS2KeyboardDevice* kbd = new PS2KeyboardDevice(ps2, intr);
    dm->addDevice(kbd);   // triggers InputManager::onDevice
    kbd->initialize();    // register IRQ; listener is already set
    return true;
}
```

### IDE disk driver

**Files:** `src/kernel/drivers/storage/ide/IdeDiskDriver.h/.cc`

```cpp
class IdeDiskDriver : public IDeviceSubscriber {
public:
    IdeDiskDriver(IdeAtaProtocol* protocol);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
};

bool IdeDiskDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IIdeDevice* ide = (IIdeDevice*) dev->queryInterface(IID_IDE_DEVICE);
    if (!ide) return false;
    if (ide->type() != IdeDeviceType::Ata) return false;

    dm->addDevice(new IdeDiskDevice(ide, protocol));
    return true;
}
```

### Bochs VGA driver (PCI match)

**Files:** `src/kernel/drivers/video/bochs/BxVgaDriver.h/.cc`

```cpp
bool BxVgaDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IBusDevice* bus = (IBusDevice*) dev->queryInterface(IID_BUS_DEVICE);
    if (!bus || bus->type() != BusType::PCI) return false;

    IPciDevice* pci = static_cast<IPciDevice*>(bus);
    if (pci->getClassCode() != PCI_CLASS_DISPLAY)  return false;
    if (pci->getVendorId()  != BOCHS_VBE_VENDOR)   return false;
    if (pci->getDeviceId()  != BOCHS_VBE_DEVICE)   return false;

    BochsVgaDevice* device = new BochsVgaDevice(pci, mem);
    if (!device->isPresent()) { delete device; return false; }

    dm->addDevice(device);
    return true;
}
```

---

## Writing a new driver — step by step

### Step 1 — Define the device class

Your device class must implement `IDevice` and any domain interface (`IBlockDevice`, `IInputDevice`, `IVideoDevice`, …).

```cpp
// src/kernel/drivers/mybus/MyDevice.h
class MyDevice : public IDevice,
                 public IMyInterface,       // domain interface
                 public IDeviceExport,      // needed for VFS visibility
                 public IProcessHandleProvider  // needed if userspace can open it
{
public:
    MyDevice(IMyRawDevice* raw);

    // IDevice
    void* queryInterface(u32 iid) override;

    // IDeviceExport — name in dev/ namespace
    const char* getClassName() override { return "myclass"; }
    const char* getName()      override { return "mydev"; }

    // IProcessHandleProvider — called by DeviceManager on open()
    IProcessHandleObject* createHandle() override;

    // IMyInterface
    // …
};
```

### Step 2 — Implement `queryInterface()`

Return `this` for every interface ID the object satisfies:

```cpp
void* MyDevice::queryInterface(u32 iid) {
    if (iid == IID_MY_INTERFACE)   return static_cast<IMyInterface*>(this);
    if (iid == IID_DEVICE_EXPORT)  return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER)return static_cast<IProcessHandleProvider*>(this);
    return nullptr;
}
```

### Step 3 — Write the driver (subscriber)

```cpp
// src/kernel/drivers/mybus/MyDriver.h
class MyDriver : public IDeviceSubscriber {
public:
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
};
```

```cpp
bool MyDriver::onDevice(IDevice* dev, IDeviceManagerPublic* dm) {
    IMyBusDevice* raw = (IMyBusDevice*) dev->queryInterface(IID_MY_BUS_DEVICE);
    if (!raw) return false;              // not mine

    dm->addDevice(new MyDevice(raw));
    return true;
}
```

### Step 4 — Register in `installDrivers()`

**File:** `src/kernel/init/installDrivers.cc`

```cpp
static MyDriver myDriver;

void installDrivers(IDeviceManagerPublic* dm) {
    // …existing subscribers…
    dm->subscribe(&myDriver);
}
```

### Step 5 — Assign an interface ID

**File:** `src/kernel/contracts/devices/deviceids.h`

```cpp
enum eDeviceIID {
    // … existing values …
    IID_MY_INTERFACE   = 14,   // next available
};
```

---

## Auto-discovery flow

```
busManager.scanBuses()
  → PciBus::scan()
      → for each PCI function: dm->addDevice(new PciDevice(...))
          → DeviceManager::addDevice()
              → for each subscriber: subscriber->onDevice(device, this)
                  → BxVgaDriver::onDevice() → matches → dm->addDevice(BochsVgaDevice)
                      → DeviceManager::addDevice()
                          → for each subscriber: subscriber->onDevice(BochsVga, this)
                              → (no match — leaf device)
  → IdeBus::scan()
      → for each slot: dm->addDevice(new IdeRawDevice(...))
          → IdeDiskDriver::onDevice() → matches → dm->addDevice(IdeDiskDevice)
```

Each `addDevice()` immediately notifies all subscribers — the chain fires depth-first. A device published by a subscriber can itself trigger further matches.

---

## DeviceEntry naming

When a device that implements `IDeviceExport` is published, `DeviceManager` auto-assigns an index within its family:

```
className="block"  baseName="disk"  index=0  →  dev/block/disk0
className="block"  baseName="disk"  index=1  →  dev/block/disk1
className="input"  baseName="keyboard"  index=0  →  dev/input/keyboard0
```

The name `baseName + index` is what appears in the `dev/` VFS namespace and what `IDevice::getName()` returns. If a device does not implement `IDeviceExport`, it is registered internally but not exposed in `dev/`.
