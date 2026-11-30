# Helpers CMake para userspace (library + userland + gui).
# Incluido desde src/CMakeLists.txt tras project() y toolchain.
#
# Paridad con los antiguos makefiles: mismos flags freestanding, mismo ruteo
# ld → objcopy → .elf. Un `userspace_flags` INTERFACE lib centraliza los flags;
# la funcion userspace_elf() encapsula el patron de generar un ELF binario.

# INTERFACE library — flags freestanding compartidos por todos los targets
# userspace. Cada target hace target_link_libraries(target PRIVATE userspace_flags)
# y hereda flags + includes + link options.
add_library(userspace_flags INTERFACE)

target_compile_options(userspace_flags INTERFACE
    $<$<COMPILE_LANGUAGE:CXX>:-m32>
    $<$<COMPILE_LANGUAGE:CXX>:-march=i686>
    $<$<COMPILE_LANGUAGE:CXX>:-ffreestanding>
    $<$<COMPILE_LANGUAGE:CXX>:-nostdlib>
    $<$<COMPILE_LANGUAGE:CXX>:-nostdinc>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-stack-protector>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-pic>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-sized-deallocation>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-sse>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-sse2>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-mmx>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-3dnow>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-avx>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-red-zone>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-tree-vectorize>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-strict-aliasing>
    $<$<COMPILE_LANGUAGE:CXX>:-mpreferred-stack-boundary=2>
    $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
)

# Los includes de las libraries (libc, libipc, libgui) se exponen via
# target_include_directories(... INTERFACE ...) desde cada library. Los
# targets que enlacen `libc libipc` reciben los -I automaticamente.

# Link options (ld directo, ver toolchain-x86.cmake). -T linker.ld lo pone
# cada userspace_elf() con la ruta especifica al script del programa.
target_link_options(userspace_flags INTERFACE
    -static -nostdlib -m elf_i386
)

# ---------------------------------------------------------------------------
# userspace_elf(name
#     SOURCES <cc/cpp/asm files>
#     LINKER_SCRIPT <path/to/linker.ld>
#     [DEPS <library gui ...>]
#     [INCLUDES <extra include dirs>]
#     [DEPLOY_DIR <bin|system/bin>]     # dir DESTINO en el FAT (sin ::/)
#     [DEPLOY_AS  <alt-name.elf>]       # nombre alternativo en disco (LFN 8.3)
# )
#
# Genera:
#   1. add_executable(<name>_raw) que produce <name>_raw.o via ld directo.
#   2. add_custom_command post-build: objcopy -O elf32-i386 -> <name>.elf
#   3. Si DEPLOY_DIR: registra stamp de deploy via add_deploy_file.
#
# Los binarios finales quedan en ${CMAKE_CURRENT_BINARY_DIR}/<name>.elf.
# Con `ninja deploy` cada .elf con DEPLOY_DIR se copia al disco solo si
# cambio desde el ultimo deploy.
# ---------------------------------------------------------------------------
function(userspace_elf name)
    cmake_parse_arguments(A "" "LINKER_SCRIPT;DEPLOY_DIR;DEPLOY_AS"
                              "SOURCES;DEPS;INCLUDES" ${ARGN})

    add_executable(${name}_raw ${A_SOURCES})
    set_target_properties(${name}_raw PROPERTIES
        OUTPUT_NAME "${name}_raw"
        SUFFIX      ".o"
    )
    # --start-group/--end-group para permitir dependencias circulares entre
    # static libs (ej: libgui/widget usa CClient de mkfree_windowclient, y
    # mkfree_windowclient usa basics/* de libgui). ld itera el grupo hasta
    # que no queden simbolos sin resolver. Flags directas a ld (no via gcc,
    # ver toolchain-x86.cmake usa CMAKE_CXX_LINK_EXECUTABLE con ld directo).
    target_link_libraries(${name}_raw PRIVATE
        userspace_flags
        --start-group ${A_DEPS} --end-group
    )
    if(A_INCLUDES)
        target_include_directories(${name}_raw PRIVATE ${A_INCLUDES})
    endif()
    if(A_LINKER_SCRIPT)
        target_link_options(${name}_raw PRIVATE "-T${A_LINKER_SCRIPT}")
        # Rebuild automatico si cambia el linker.ld
        set_target_properties(${name}_raw PROPERTIES
            LINK_DEPENDS "${A_LINKER_SCRIPT}"
        )
    endif()

    # Post-build: objcopy raw.o -> .elf en el mismo dir. BYPRODUCTS declara
    # el .elf como output del target para que otros (deploy) puedan depender
    # de el.
    set(elf_path "${CMAKE_CURRENT_BINARY_DIR}/${name}.elf")
    add_custom_command(TARGET ${name}_raw POST_BUILD
        COMMAND "${TOOLCHAIN_OBJCOPY}" -O elf32-i386
                "$<TARGET_FILE:${name}_raw>" "${name}.elf"
        BYPRODUCTS ${elf_path}
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "objcopy -> ${name}.elf"
    )

    # Mirror + deploy: si DEPLOY_DIR seteado, copiar el .elf al espejo
    # `root/DEPLOY_DIR/` (etapa 1) y desplegar al disco (etapa 2). Ambos
    # cubiertos por add_mirror_file — pipeline en dos pasos con detección
    # incremental via stamps ninja.
    if(A_DEPLOY_DIR)
        set(disk_name "${name}.elf")
        if(A_DEPLOY_AS)
            set(disk_name "${A_DEPLOY_AS}")
        endif()
        add_mirror_file(${elf_path} ${A_DEPLOY_DIR}/${disk_name})
    endif()
endfunction()
