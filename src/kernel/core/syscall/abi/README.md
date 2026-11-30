# kernel/core/syscall/abi/

Enums de comandos ABI kernel↔userspace. Un archivo por dominio.

## Reglas

- Todo enum que represente un código de syscall o subcomando dispatcher va aquí.
- Un archivo por dominio (Syscall, Vfs, Console, AdminProcess, Semaphore,
  SharedMemory, Clock, …). Facilita mantener sincronizado el ABI con
  `library/includes/` — cada archivo tiene una nota `//SYNC WITH:` visible.
- Solo headers puros — sin `.cpp` compañero.
- Los consumidores (`.cc`s del kernel que despachan por estos enums) incluyen
  el archivo ABI directamente. **No hay `#include` puente** en los headers de
  clase (`SystemCall.h`, `IConsole.h`, `AdminProcess.h`, …).

## Contenido actual

| Archivo | Rol |
|---|---|
| `SyscallAbi.h` | `eSystemCall` (dispatcher nivel 1) + `eCommandSytem` (subcomandos sysSystem) |
| `VfsAbi.h` | Subcomandos `sysFileSystem` (NEW_FOLDER, OPEN_FILE, READ_FILE, ...) + flags open/seek + códigos error VFS |
| `ConsoleAbi.h` | `commandConsole` (ioctl nuevo) + `eCommandConsole` (LEGACY sysConsole) |
| `AdminProcessAbi.h` | Subcomandos `sysAdminProcess` (cmpExecV, cmpExit, cmpCreateThread, ...) |
| `SemaphoreAbi.h` | Subcomandos `sysExclusion` (cmeNewSemaphore, cmeWaitSemaphore, ...) |
| `SharedMemoryAbi.h` | Subcomandos `sysSharedMemory` (cmsGetZone, cmsAddZone, cmsSharedZone) |
| `ClockAbi.h` | Subcomandos del driver Clock (cmtGetTimeU32) |
