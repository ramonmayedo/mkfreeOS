# Deploy incremental al disco via ninja.
#
# Cada llamada a add_deploy_file(<local> <disk-path>) registra un stamp file en
# build/.deploy-stamps/. El stamp depende del archivo local. Al hacer
# `ninja deploy`, ninja recorre el DAG y ejecuta mcopy SOLO para los stamps
# outdated (input mas nuevo que stamp).
#
# Sin state file manual. Sin script bash. Cero mcopy si nada cambio.
#
# Nota: mcopy sobre disk.img NO soporta acceso concurrente (corromperia la FAT).
# Todos los stamps del target `deploy` corren en el mismo job pool serial.

# Job pool con 1 slot — fuerza los mcopy a correr secuencialmente incluso
# con `ninja -j N deploy`.
set_property(GLOBAL PROPERTY JOB_POOLS deploy_disk=1)

# Offset (bytes) de la primera particion FAT32 en disk.img. Sector 63 * 512.
# Override con -DDEPLOY_DISK_OFFSET_BYTES=... si cambia la tabla de particion.
set(DEPLOY_DISK_OFFSET_BYTES "32256" CACHE STRING
    "Byte offset de la particion FAT32 en disk.img")

set(DEPLOY_DISK_IMG "${CMAKE_SOURCE_DIR}/disk.img"
    CACHE FILEPATH "Path al disk.img target del deploy")

# Colecciona stamps globalmente para el target agregador `deploy`.
set_property(GLOBAL PROPERTY DEPLOY_STAMPS "")

# add_deploy_file(<local_path> <disk_path>)
#   local_path: ruta absoluta al archivo fuente (input).
#   disk_path : path destino RELATIVO a la raiz del FAT (sin ::/).
function(add_deploy_file local_path disk_path)
    set(stamp "${CMAKE_BINARY_DIR}/.deploy-stamps/${disk_path}.stamp")
    get_filename_component(stamp_dir ${stamp} DIRECTORY)

    # wsl invoca mtools bajo Windows; en Linux nativo sacar el `wsl` prefix
    # con -DDEPLOY_WSL_PREFIX="".
    if(NOT DEFINED DEPLOY_WSL_PREFIX)
        set(DEPLOY_WSL_PREFIX "wsl" CACHE STRING
            "Prefijo para invocar mtools (wsl en Windows, vacio en Linux)")
    endif()

    # Traducir paths Windows (C:/...) a paths WSL (/mnt/c/...) para que
    # mcopy dentro de WSL pueda abrirlos. Si DEPLOY_WSL_PREFIX esta vacio
    # (Linux nativo), el path se pasa tal cual.
    if(DEPLOY_WSL_PREFIX STREQUAL "wsl")
        string(REGEX REPLACE "^([A-Za-z]):/" "/mnt/\\1/" wsl_local "${local_path}")
        string(TOLOWER "${wsl_local}" wsl_local)
        # TOLOWER destruye el caso — solo aplicar al prefijo /mnt/X/. Truco:
        # transformar solo el drive letter.
        string(REGEX REPLACE "^([A-Za-z]):/" "/mnt/\\1/" wsl_local "${local_path}")
        string(REGEX REPLACE "^/mnt/([A-Z])/" "/mnt/\\1/" wsl_local "${wsl_local}")
        # bash necesita minusculas para el drive letter — /mnt/C/ falla.
        string(REGEX MATCH "^/mnt/([A-Za-z])/" _m "${wsl_local}")
        if(CMAKE_MATCH_1)
            string(TOLOWER "${CMAKE_MATCH_1}" _lower)
            string(REGEX REPLACE "^/mnt/([A-Za-z])/" "/mnt/${_lower}/" wsl_local "${wsl_local}")
        endif()

        string(REGEX REPLACE "^([A-Za-z]):/" "/mnt/\\1/" wsl_img "${DEPLOY_DISK_IMG}")
        string(REGEX MATCH "^/mnt/([A-Za-z])/" _m "${wsl_img}")
        if(CMAKE_MATCH_1)
            string(TOLOWER "${CMAKE_MATCH_1}" _lower)
            string(REGEX REPLACE "^/mnt/([A-Za-z])/" "/mnt/${_lower}/" wsl_img "${wsl_img}")
        endif()
    else()
        set(wsl_local "${local_path}")
        set(wsl_img   "${DEPLOY_DISK_IMG}")
    endif()

    # Extraer el dir padre del disk_path — si no existe en el FAT, mmd lo
    # crea. mmd si ya existe puede colgarse con stdin (bug historico de mtools
    # bajo WSL); mdir + fallback evita el hang.
    get_filename_component(disk_dir "${disk_path}" DIRECTORY)
    if(disk_dir STREQUAL "")
        set(ensure_dir_cmd ${CMAKE_COMMAND} -E true)
    else()
        set(ensure_dir_cmd bash -c
            "mdir -i '${wsl_img}@@${DEPLOY_DISK_OFFSET_BYTES}' '::/${disk_dir}' >/dev/null 2>&1 || \
             mmd -i '${wsl_img}@@${DEPLOY_DISK_OFFSET_BYTES}' '::/${disk_dir}'")
        if(DEPLOY_WSL_PREFIX STREQUAL "wsl")
            set(ensure_dir_cmd wsl ${ensure_dir_cmd})
        endif()
    endif()

    add_custom_command(
        OUTPUT  ${stamp}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${stamp_dir}
        COMMAND ${ensure_dir_cmd}
        COMMAND ${DEPLOY_WSL_PREFIX} mcopy -i "${wsl_img}@@${DEPLOY_DISK_OFFSET_BYTES}"
                        -o "${wsl_local}" "::/${disk_path}"
        COMMAND ${CMAKE_COMMAND} -E touch ${stamp}
        DEPENDS ${local_path}
        JOB_POOL deploy_disk
        COMMENT "deploy -> ::/${disk_path}"
        VERBATIM
    )

    # Wrap en un custom target por-stamp — hace el stamp visible cross-subdir.
    # add_custom_command(OUTPUT ...) solo es visible en su directorio; el
    # target agregador `deploy` vive en el root y no lo encontraria sin este
    # wrap. El nombre del target se deriva del disk_path (unico).
    string(MAKE_C_IDENTIFIER "deploy_stamp_${disk_path}" target_name)
    add_custom_target(${target_name} DEPENDS ${stamp})

    set_property(GLOBAL APPEND PROPERTY DEPLOY_STAMPS ${stamp})
    set_property(GLOBAL APPEND PROPERTY DEPLOY_TARGETS ${target_name})
endfunction()

# ensure_disk_dir(<disk_path>)
#   Registra un stamp de "directorio existe" (mmd si no existe). Se ejecuta
#   una vez por config-reload. Los mcopy de archivos NO dependen de estos —
#   mcopy crea implicitamente los subdirs con -o. Sin embargo mantener un
#   stamp por dir sirve para poder listar la estructura.
#
# NOTA: en la practica omitimos esta funcion — mcopy con path completo
# ya crea la ruta si falta. Se deja como ref si en el futuro necesitamos
# metadata (perms, etc.).

# Al final del proyecto, expandir la lista global en un target agregador.
# Se llama desde el CMakeLists raiz DESPUES de add_subdirectory de todos
# los productores de stamps.
function(add_deploy_aggregator_target)
    get_property(all_targets GLOBAL PROPERTY DEPLOY_TARGETS)
    add_custom_target(deploy DEPENDS ${all_targets}
        COMMENT "Deploy incremental de root/ al disco"
    )
endfunction()

# ---------------------------------------------------------------------------
# add_mirror_file(<build_file> <root_rel_path>)
#
# Etapa 1 del pipeline mirror-real: copia build_file -> root/root_rel_path
# solo si el contenido difiere (cmake -E copy_if_different). Sirve para que
# `src/root/` sea el mirror literal del filesystem del disco tras el build.
#
# Automaticamente registra tambien la etapa 2 (mcopy root -> disco) via
# add_deploy_file — asi el caller solo tiene que declarar el mirror y
# ambos stamps se resuelven.
#
# Uso tipico (desde userspace_elf): cada .elf compilado se copia al mirror
# en su DEPLOY_DIR canonico (bin/ o system/bin/).
# ---------------------------------------------------------------------------
function(add_mirror_file build_file root_rel_path)
    set(root_path "${CMAKE_SOURCE_DIR}/root/${root_rel_path}")
    set(mirror_stamp "${CMAKE_BINARY_DIR}/.mirror-stamps/${root_rel_path}.stamp")
    get_filename_component(mirror_stamp_dir ${mirror_stamp} DIRECTORY)
    get_filename_component(root_dir ${root_path} DIRECTORY)

    add_custom_command(
        OUTPUT  ${root_path} ${mirror_stamp}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${root_dir}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${mirror_stamp_dir}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${build_file} ${root_path}
        COMMAND ${CMAKE_COMMAND} -E touch ${mirror_stamp}
        DEPENDS ${build_file}
        COMMENT "mirror -> root/${root_rel_path}"
    )

    # Wrap en un target — igual que add_deploy_file, cross-subdir visible.
    string(MAKE_C_IDENTIFIER "mirror_${root_rel_path}" mirror_target)
    add_custom_target(${mirror_target} DEPENDS ${mirror_stamp})

    # Etapa 2: el archivo del mirror se registra automaticamente para deploy.
    # Asi los llamadores usan una sola macro (add_mirror_file) y el flujo
    # completo build -> root -> disco queda cubierto.
    add_deploy_file(${root_path} ${root_rel_path})
endfunction()
