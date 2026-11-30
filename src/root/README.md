# root/ — árbol raíz del filesystem del disco

Este directorio es el **mirror del filesystem** que se despliega en `disk.img`.
Todo lo que va aquí es **runtime resource** — nunca código fuente, nunca
artefactos de build.

## Layout objetivo

```
root/
  system/           # recursos del sistema (layouts teclado, temas, config)
    keyboard/
      layouts/      # .klm — mapas de teclado por idioma
    fonts/          # fuentes bitmap/vectorial (futuro)
    themes/         # temas del WindowServer (futuro)
  bin/              # binarios estáticos incluidos en el sistema (futuro)
  etc/              # configuración global (futuro)
  home/             # home directories (futuro)
  tmp/              # temporal (usualmente vacío al deploy)
```

## Reglas

**SÍ va aquí:**
- Recursos consumidos por el kernel o userspace en runtime (fonts, layouts, temas, config).
- Binarios pre-instalados del sistema (`bin/`).

**NO va aquí:**
- Código fuente (`kernel/`, `gui/`, `library/`, `userland/` viven a nivel `src/`).
- Artefactos de build (`build/`, `.o`, `.elf` intermedios).
- Herramientas de desarrollo (`tools/` a nivel `src/`).

## Deploy

Hoy los archivos se copian a mano a la partición del disco vía `mtools`.
Cuando exista `tools/mkimage/`, empaquetará este árbol en `disk.img`
automáticamente al build — un solo comando y el filesystem del disco
refleja `root/` exactamente.
