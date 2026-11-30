# Código común a toda la familia Intel (x86 + x64).
# Estos archivos no contienen nada específico de 32 o 64 bit:
# I/O de puertos, PIC, IOAPIC, PIT, Atomic, MemoryMapProvider, Architecture.

target_sources(kernel PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Io.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/Pic8259.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/Ioapic.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/Pit8253.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/Architecture.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/Atomic.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/MemoryMapProvider.cc
)
