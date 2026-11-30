# root/ — mirror del filesystem del disco (runtime assets).
#
# Cada archivo bajo root/ se registra automaticamente para deploy al FAT
# preservando su ruta relativa. Los README.md se saltan (docs del repo).
#
# Los .elf compilados (userland, gui) NO viven aqui — se registran desde
# sus propios CMakeLists via userspace_elf(... DEPLOY_DIR ...).

file(GLOB_RECURSE ROOT_ASSETS
     RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
     ${CMAKE_CURRENT_SOURCE_DIR}/*)

foreach(f ${ROOT_ASSETS})
    # Saltar READMEs y CMakeLists (docs/build files del repo, no runtime).
    if(f MATCHES "README\\.md$")
        continue()
    endif()
    if(f MATCHES "CMakeLists\\.txt$")
        continue()
    endif()
    # .elf y kernel.bin vienen via add_mirror_file (auto-registran su deploy).
    # Excluirlos del glob evita doble-registro cuando ya existen tras un build.
    if(f MATCHES "\\.elf$")
        continue()
    endif()
    if(f STREQUAL "kernel.bin")
        continue()
    endif()
    add_deploy_file(${CMAKE_CURRENT_SOURCE_DIR}/${f} ${f})
endforeach()
