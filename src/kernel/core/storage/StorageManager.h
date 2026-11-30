#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

//Dueno de todo el subsistema de almacenamiento. Inicializa PartitionManager
//y FsManager, registra sus drivers, cablea el subscribe BlockManager->
//PartitionManager, y dispara la enumeracion de discos — todo en orden. La
//cadena resultante es DeviceManager -> BlockManager -> PartitionManager ->
//FsManager -> VolumeManager (auto-mount en el VFS).
//
//kernel.cc solo llama initialize() dentro del kernel task boot_finalize
//(scheduler activo -> path async DMA en los probes MBR/FAT).
//
//Sub-fase futura: kernel thread residente esperando eventos hotplug.
class StorageManager {
public:
    //Setup — subscribe partitionManager, registra drivers. Sin I/O.
    void initialize();
    //Activacion — dispara blockManager.start() que publica los devices
    //ya capturados a partitionManager (MBR probes con scheduler activo).
    void start();
};

#endif
