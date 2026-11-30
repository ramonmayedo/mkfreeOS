#pragma once

enum eDeviceIID {
    IID_BLOCK           = 1,
    IID_INPUT           = 2,
    IID_VIDEO           = 3,
    IID_CONSOLE_TEXT    = 4,   //Console de texto — write() + command()/ioctl.
    IID_CPU             = 5,   //Procesador fisico — ICpuDevice.
    IID_RTC             = 6,   //Real-Time Clock hardware — IRtcDevice (RtcCmos).
    IID_BUS             = 7,   //IBus — filtrado por BusManager (Pci, Usb, ...).
    IID_BUS_DEVICE      = 8,   //IBusDevice — filtrado por driver matchers (BxVga, ...).
    IID_IDE_DEVICE      = 9,   //IIdeDevice — raw device en bus IDE, discriminado por type().
    IID_HANDLE_PROVIDER = 10,  //Device sabe fabricar su handle POSIX (IProcessHandleProvider).
    IID_DEVICE_EXPORT     = 11,  //Device autodescriptivo — getClassName + getName para registro en namespace.
    IID_DEVICE_INFO       = 12,  //Device con propiedades descriptivas (IDeviceInfo, diccionario key/value).
    IID_PS2_DEVICE        = 13,  //IPS2Device — raw en bus PS/2, discriminado por type().
};
