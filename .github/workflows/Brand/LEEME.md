# Marca DJAMP para plugins

Copia esta carpeta `Brand/` en cada plugin nuevo. En su `CMakeLists.txt`, después de `juce_add_plugin`:

    include(Brand/brand.cmake)
    target_link_libraries(MiPlugin PRIVATE DjampBrand)

En el editor: `#include "DjampBrand.h"`, un miembro `brand::Look`, y en `paint`:
`brand::drawBackground (g, getLocalBounds()); brand::drawStrip (g, getHeight(), "NOMBRE DEL PLUGIN");`

## Reglas
- **Franja izquierda** con el logo y el nombre en vertical. Siempre en el mismo sitio.
- **Un solo botón de acero** (`brand::Button::primary`) por plugin: la acción principal.
- **Azul hielo** solo para lo que está activo. Cobre, violeta y acero sirven para distinguir partes.
- **Letra:** `brand::titleFont` para títulos y `brand::bodyFont` para controles y textos.
- **Nada de adorno:** cada perilla o medidor controla o muestra algo real.
- Todo botón con solo un icono lleva nombre: `setup (icono, "Qué hace")`.

Saira es de licencia libre (SIL OFL, `Fonts/OFL.txt`): se puede incluir en plugins de pago.
