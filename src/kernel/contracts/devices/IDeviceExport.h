#ifndef IDEVICEEXPORT_H
#define IDEVICEEXPORT_H

//Metadatos autodescriptivos de un IDevice. El DeviceManager consulta esta
//interfaz al registrar (via queryInterface(IID_DEVICE_EXPORT)) para construir la
//entrada de namespace "<class>/<name>" (openable via VFS como "a/<class>/<name>").
//No hereda de IDevice — se implementa en paralelo (multi-inheritance, como
//IInputDevice/IBlockDevice/IVideoDevice).
class IDeviceExport {
public:
    virtual ~IDeviceExport() {}
    virtual const char* getClassName() = 0;   //Categoria: "input", "video", "block", "console"...
    virtual const char* getName()      = 0;   //Base name SIN indice: "keyboard", "mouse", "disk"...
                                              //El DeviceManager anade el indice por familia.
};

#endif
