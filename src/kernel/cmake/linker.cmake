# Post-build: objcopy kernel.o (ELF32) -> kernel.bin (raw binary bootable).
# Paridad con la regla del makefile:
#   $(OBJCOPY) -R .note -R .comment -R .eh_frame -S -O binary kernel.o kernel.bin

function(kernel_objcopy target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${TOOLCHAIN_OBJCOPY}"
                -R .note -R .comment -R .eh_frame -S -O binary
                "$<TARGET_FILE:${target}>" kernel.bin
        # kernel.bin sale en build/x86-debug/kernel/ (junto al kernel.o).
        # imagebuilder/image.asm resuelve INCBIN "../kernel/kernel.bin" desde
        # su WORKING_DIRECTORY = build/x86-debug/imagebuilder/.
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "objcopy -> kernel.bin (raw bootable en build/kernel/)"
    )
endfunction()
