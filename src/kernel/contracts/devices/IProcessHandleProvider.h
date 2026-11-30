#pragma once
class IProcessHandleObject;

//Interfaz separada de IDevice para la creacion de handles POSIX por proceso.
//No todo IDevice necesita ser accesible desde proceso (buses internos, etc.).
class IProcessHandleProvider {
public:
    virtual ~IProcessHandleProvider() {}
    virtual IProcessHandleObject* createHandle() = 0;
};
