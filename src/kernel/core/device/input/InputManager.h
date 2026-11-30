#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H
#include "../../../contracts/managers/IInputManagerPublic.h"
#include "../../../contracts/devices/IInputEventListener.h"
#include "../../../contracts/managers/IDeviceSubscriber.h"
#include "../../../libs/collections/List.h"
#include "../../../libs/collections/LockedList.h"
#include "../../../libs/collections/SpscRingBuffer.h"

class IInputDevice;
class IDeviceManagerPublic;

class InputManager : public IInputManagerPublic, public IDeviceSubscriber,
                     public IInputEventListener {
public:
    InputManager();

    //IInputManagerPublic
    int  readEvent(u32 deviceId, InputEvent& e) override;

    //IInputEventListener — recibe eventos publicados por los devices.
    void onInputEvent(const InputEvent& e) override;

    //Metodos internos — solo core (kernel.cc, InputManager.cc, listeners).
    void initialize();
    void registerDevice(IInputDevice* d);
    void notifyInput(const InputEvent& e);
    void subscribe(IInputEventListener* listener);

    //IDeviceSubscriber
    bool onDevice(IDevice* device, IDeviceManagerPublic* dm) override;

private:
    //Un ring per-device. Indexado por deviceId (slot 0 no usado — INPUT_DEV_*
    //arranca en 1). MAX_INPUT_DEVICES con headroom para futuros devices
    //(touch, tablet, gamepad, etc.).
    //
    //Lock-free: cada ring es SPSC. Productor único = IRQ handler del device
    //(un solo CPU con IRQs off en su critical section). Consumidor único =
    //el syscall read(fd) del thread userspace que polls ese device.
    //
    //Cero heap ops en el hot path del IRQ (antes: `new InputEvent(e)` +
    //`List::add` → 2 heap allocs por evento del mouse/teclado).
    static const u32 MAX_INPUT_DEVICES = 4;
    static const u32 RING_CAPACITY     = 256;   //256 * 16 B = 4 KB per device
    SpscRingBuffer<InputEvent, RING_CAPACITY> _rings[MAX_INPUT_DEVICES];

    //devices: mutado sólo desde onDevice() en boot init (single-thread por
    //invariante). NUNCA walked desde IRQ. Safe sin lock hoy. Si el futuro
    //agrega hot-plug runtime → migrar a LockedList<IInputDevice*>.
    List<IInputDevice*>*              devices;
    //subscribers: walked desde IRQ (onInputEvent) y mutado desde userspace
    //(subscribe). LockedList cierra el race para el día que se remueva `cli`
    //de asm_syscall.
    LockedList<IInputEventListener*>* subscribers;
};

#endif
