#ifndef PS2DEVICETYPE_H
#define PS2DEVICETYPE_H

//Tipo de dispositivo en el bus PS/2 (Intel 8042). Determina el puerto y el
//protocolo (keyboard scancodes vs. mouse packets). Contrato puro: solo datos.
enum class Ps2DeviceType {
    Keyboard,   //puerto 1 del 8042
    Mouse       //puerto 2 del 8042 (auxiliar)
};

#endif
