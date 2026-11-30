target_sources(kernel PRIVATE
    ElfProcessImage.cc
    ElfImageBuilder.cc
    UserStackBuilder.cc
    Thread.cc
    ThreadManager.cc
    Process.cc
    ProcessManager.cc
    AdminProcess.cc
    ThreadService.cc
    ElfLoader.cc
    WaitManager.cc
    SleepManager.cc
    ProcessNamespace.cc
    ProcessListObjectInfo.cc
    ProcessObjectInfo.cc
    ProcGlobalInfo.cc
)
