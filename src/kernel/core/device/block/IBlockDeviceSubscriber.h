#pragma once
class IBlockDevice;

//Suscriptor que recibe IBlockDevice* ya envueltos con cache por BlockManager.
//CPartitionManager implementa esta interfaz para que sus partition drivers
//y los FS lean siempre a traves de la cache, nunca del driver raw.
class IBlockDeviceSubscriber {
public:
    virtual ~IBlockDeviceSubscriber() {}
    virtual void onBlockDevice(IBlockDevice* device) = 0;
};
