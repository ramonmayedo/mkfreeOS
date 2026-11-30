#ifndef IVIDEOMANAGERPUBLIC_H
#define IVIDEOMANAGERPUBLIC_H

class IVideoDevice;

//API "hacia fuera" del VideoManager — lo que un aggregator o consumidor externo
//puede pedir. Hoy solo el aggregator SystemVideoDevice lo usa: llama getPrimary()
//dentro de createHandle() para envolver el device primario en un VideoDeviceObject.
class IVideoManagerPublic {
public:
    virtual ~IVideoManagerPublic() {}
    virtual IVideoDevice* getPrimary() = 0;
};

#endif
