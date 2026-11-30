add_subdirectory(compiler)
add_subdirectory(sys)
add_subdirectory(device)
add_subdirectory(ipc)
add_subdirectory(memory)
add_subdirectory(object)
add_subdirectory(process)
add_subdirectory(socket)
add_subdirectory(storage)
add_subdirectory(sync)
add_subdirectory(time)
add_subdirectory(vfs)

# Sources del propio core/ (paridad con core/makefile)
target_sources(kernel PRIVATE
    kernel.cc
    syscall/SystemCall.cc
    syscall/handlers/console.cc
    syscall/handlers/time.cc
    syscall/handlers/filesystem.cc
    syscall/handlers/adminProcess.cc
    syscall/handlers/exclusion.cc
    syscall/handlers/system.cc
    syscall/handlers/log.cc
    syscall/handlers/memory.cc
    syscall/handlers/socket.cc
    log/Log.cc
    device/console/KPrintf.cc
    interrupt/InterruptManager.cc
    scheduler/RoundRobinPolicy.cc
    scheduler/Scheduler.cc
    scheduler/SchedulerService.cc
)
