#include "InputManager.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IInputDevice.h"
#include "../../../defines/errno.h"
#include "../../../core/process/IWaitManager.h"
#include "../../score.h"

extern KernelCore core;

InputManager::InputManager() : devices(0), subscribers(0) {}

void InputManager::initialize() {
    devices     = new List<IInputDevice*>;
    subscribers = new LockedList<IInputEventListener*>;
    //_rings son array de value — construction default (head=0, tail=0) ya
    //ocurre en el ctor de InputManager (miembros no-puntero se
    //default-construct antes del cuerpo del ctor).
}

void InputManager::registerDevice(IInputDevice* d) {
    devices->add(d);
}

void InputManager::subscribe(IInputEventListener* listener) {
    subscribers->add(listener);
}

bool InputManager::onDevice(IDevice* device, IDeviceManagerPublic* dm) {
    (void) dm;
    IInputDevice* input = (IInputDevice*)device->queryInterface(IID_INPUT);
    if(!input) return false;
    input->setEventListener(this);   //back-inject: el device ya sabe a quien avisar
    registerDevice(input);
    return true;
}

//Llamado desde IRQ context (mouse/teclado IRQ handler). Cero heap ops en el
//path — push al ring es lock-free (SpscRingBuffer). subscribers walk itera
//sin alloc. `notifyInput` sí allocca dentro de SyncService/WaitManager (path
//residual a migrar en Fase 2.5).
void InputManager::onInputEvent(const InputEvent& e) {
    //Guard por bounds: INPUT_DEV_* arranca en 1, slot 0 desperdiciado por
    //simplicidad. deviceId >= MAX_INPUT_DEVICES es un bug del device — no
    //loguear en IRQ context, silencio.
    if (e.device < MAX_INPUT_DEVICES)
        _rings[e.device].push(e);   //silencia drop si el ring está full

    //Walk atómico de subscribers. Toma lock una vez, itera, suelta —
    //evita el overhead de lock/unlock por cada getItem. Cost: ~20 ciclos
    //para la operación entera con 1-2 subscribers típicos.
    //
    //Contract con implementers de IInputEventListener::onInputEvent:
    //  - NO bloquear (SpinlockIrq mantiene IRQs off en el CPU local).
    //  - NO re-llamar al InputManager (deadlock recursivo).
    subscribers->lock();
    List<IInputEventListener*> &snap = subscribers->unlocked();
    for (int i = 0; i < snap.count(); i++)
        snap.getItem(i)->onInputEvent(e);
    subscribers->unlock();

    notifyInput(e);
}

void InputManager::notifyInput(const InputEvent& e) {
    core.syncService.notify(WAIT_INPUT, e.device);
}

int InputManager::readEvent(u32 deviceId, InputEvent& e) {
    if (deviceId >= MAX_INPUT_DEVICES) return -EAGAIN;
    return _rings[deviceId].pop(e) ? 0 : -EAGAIN;
}
