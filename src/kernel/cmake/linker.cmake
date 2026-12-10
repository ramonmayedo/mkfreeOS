# Post-build: objcopy kernel.o (ELF32) -> kernel.bin (raw binary bootable).
# Paridad con la regla del makefile:
#   $(OBJCOPY) -R .note -R .comment -R .eh_frame -S -O binary kernel.o kernel.bin

function(kernel_objcopy target)
    set(KERNEL_BIN ${CMAKE_CURRENT_BINARY_DIR}/kernel.bin)
    add_custom_command(
        OUTPUT  ${KERNEL_BIN}
        COMMAND "${TOOLCHAIN_OBJCOPY}"
                -R .note -R .comment -R .eh_frame -S -O binary
                "$<TARGET_FILE:${target}>" kernel.bin
        DEPENDS ${target}
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "objcopy -> kernel.bin (raw bootable en build/kernel/)"
    )
    add_custom_target(kernel_bin ALL DEPENDS ${KERNEL_BIN})
endfunction()
