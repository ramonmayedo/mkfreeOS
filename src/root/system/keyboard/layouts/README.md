# Keyboard Layout files (.klm)

Layouts físicos → Unicode. Consumidos por el WindowServer para traducir
`KeyCode` físico (emitido por el driver PS/2) hacia codepoints Unicode que el
motor de texto renderiza con la fuente activa.

## Pipeline

```
Tecla física          →   KeyCode
      ↓                   (driver PS/2, kernel)
InputEvent {code, mods} →  /dev/input/keyboard (16 bytes por evento)
      ↓
KeyboardLayout (es)   →   U+00F1 (ñ)
      ↓
WindowServer → app GUI (mkfree_msg)
      ↓
Motor de texto → Font → Bitmap/Glyph
```

**Separación clave:** KeyEvent (tecla física, `KEY_ENTER`, `KEY_LEFT`, `KEY_F1`)
es distinto de CharacterEvent (Unicode). El layout SOLO produce Unicode para
teclas que generan carácter. Todo lo demás — Enter, arrows, F-keys,
modificadores — devuelve `KEY_NONE_CP = 0xFFFFFFFF`. El consumidor decide qué
hacer con el KeyEvent (terminal: '\n' | editor Win: CRLF | diálogo: aceptar |
botón: click).

## Formato binario

  `KEY_COUNT` scancodes × 4 modificadores × 4 bytes (char32_t codepoint) =
  **1680 bytes** (con `KEY_COUNT = 105` en el enum actual).

  Layout de memoria (little-endian, indexado por `KeyCode` enum value —
  NO por scancode PS/2):

  ```cpp
  enum LayoutModifier {
      LayoutNormal      = 0,
      LayoutShift       = 1,
      LayoutCtrl        = 2,
      LayoutAltGr       = 3,
      LayoutModifierCount = 4,
  };

  constexpr char32_t KEY_NONE_CP = 0xFFFFFFFF;

  char32_t codepoint[KEY_COUNT][LayoutModifierCount];
  ```

  Semántica:
  - Codepoint Unicode válido (`0x00000000`–`0x0010FFFF`) → tecla produce carácter.
  - `KEY_NONE_CP` (`0xFFFFFFFF`) → tecla NO produce carácter (Enter, arrows, Fx,
    modificadores, teclas sin definir).

  `char32_t` cubre todo Unicode incluyendo planos suplementarios (emoji 😀,
  CJK completo, etc.). 1680 bytes por layout es completamente despreciable.

## Layouts incluidos

  - `us.klm`  US English  (ASCII básico).
  - `es.klm`  Español ES  (con ñ, Ñ, ¿, ¡; acentos muertos ´, `, ¨; símbolos AltGr).

## Ubicación fuente / runtime

- **Fuente en el repo:** `src/root/system/keyboard/layouts/{us,es}.klm`.
- **Path canónico en el disco:** `system/keyboard/layouts/` (el árbol `root/`
  se refleja tal cual en la raíz del filesystem del disco).
- **Generador:** `src/tools/gen_layouts.py` — regenera ambos `.klm` desde
  las tablas Python. Ejecutar `python3 tools/gen_layouts.py` desde `src/`.
- **Enum KeyCode:** definido en `library/includes/input.h` (userspace) y
  en `kernel/contracts/devices/KeyCode.h` (kernel). Cualquier cambio de orden
  o adición de un `KEY_*` debe reflejarse en los tres sitios + regenerar `.klm`.

## Selección de columna al traducir

En `KeyboardLayout::translate(kc, mods)` (WindowServer):

| Modifier state       | Column        |
|----------------------|---------------|
| `MOD_ALTGR` set      | LayoutAltGr (3) |
| `MOD_CTRL` set       | LayoutCtrl (2)  |
| `MOD_SHIFT` set      | LayoutShift (1) |
| else                 | LayoutNormal (0)|

**CapsLock:** invierte Shift **sólo para letras** (columna Normal es letra a-z
ASCII 0x61–0x7A). El toggle se aplica en runtime en `translate()` mirando el
codepoint resultante.

## Instalación runtime

El WindowServer carga al arranque el layout seleccionado (por defecto `es.klm`)
desde `system/keyboard/layouts/` en la partición del disco. Si el archivo no
existe, el WindowServer arranca sin crash y todas las teclas devuelven
codepoint = `KEY_NONE_CP` (silencio).
