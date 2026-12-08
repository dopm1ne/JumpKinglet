#pragma once

namespace menu_ui {

// Text and order are shared by the front and pause/fallback renderers.
// Only the back label differs between their visual layouts.
struct Labels {
    const char* main[5];
    const char* options[5];
    const char* extras[5];
};

constexpr Labels labels(bool spanish, bool compactBack) {
    const auto tr = [spanish](const char* en, const char* es) {
        return spanish ? es : en;
    };
    const char* back = compactBack ? "<" : tr("Back", "Volver");
    return {
        {tr("Continue", "Continuar"), tr("New Game", "Nueva partida"),
         tr("Extras", "Extras"), tr("Options", "Opciones"), tr("Quit", "Salir")},
        {tr("Graphics", "Gráficos"), tr("Controls", "Controles"),
         tr("Audio", "Audio"), tr("In-Game", "En juego"), back},
        {tr("Inventory", "Inventario"), tr("Credits", "Créditos"),
         tr("Attribution", "Atribución"), tr("Run Stats", "Estadísticas"), back}
    };
}

} // namespace menu_ui
