#include "StorageManager.h"
#include "../score.h"
#include "../../partition/mbr/MbrPartitionDriver.h"
#include "../../partition/iso/IsoPartitionDriver.h"
#include "../../fs/fat/FatDriver.h"
#include "../../fs/iso9660/Iso9660Driver.h"

extern KernelCore core;

void StorageManager::initialize() {
    core.partitionManager.initialize();
    core.partitionManager.addDriver(new MbrPartitionDriver);
    core.partitionManager.addDriver(new IsoPartitionDriver);

    core.fsManager.initialize(&core.partitionManager);
    core.fsManager.addDriver(new FatDriver);
    core.fsManager.addDriver(new Iso9660Driver);

    core.blockManager.subscribe(&core.partitionManager);
    //Los discos IDE se publican via busManager.scanBuses() → ide.scan → BlockManager captura.
    //BlockManager NO notifica partitionManager todavia — eso ocurre en start().
}

void StorageManager::start() {
    core.blockManager.start();
}
