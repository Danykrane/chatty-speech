#ifndef GUI_TOOLKIT_THEME_PALETTE_HPP
#define GUI_TOOLKIT_THEME_PALETTE_HPP

#include <QColor>
#include <QString>
#include <cstdint>

namespace gui::toolkit::theme {

/*!
 * Two-variant theme palette. Mirrors the token table documented in
 * `resources/themes/Satellite{Dark,Light}/colors.md` and the hex
 * literals used by the corresponding `style.qss` files.
 *
 * The Palette is the single source of truth for any *C++* code that
 * needs a QColor at runtime (qwt plot painters, custom delegates,
 * `QPainter::setBrush` calls, etc.) — the matching QSS files keep the
 * same hex values inline because Qt's stylesheet engine cannot resolve
 * C++ symbols. If you change a token here, change the corresponding
 * hex in colors.md *and* in the style.qss for the matching theme. The
 * `scripts/build_light_theme.py` regenerator helps keep
 * SatelliteLight/style.qss in lock-step with SatelliteDark.
 *
 * Usage:
 *
 *     const auto palette = gui::toolkit::theme::darkPalette();
 *     painter.setBrush(palette.accent);
 *     widget->setStyleSheet(QStringLiteral("color: %1;").arg(palette.textPrimary.name()));
 *
 * Or feed a runtime `Theme` enum through:
 *
 *     const auto palette = gui::toolkit::theme::paletteFor(Theme::Light);
 */

enum class Theme : std::int8_t {
    Dark,
    Light,
};

struct Palette {
    // Surfaces
    QColor bgBase;
    QColor bgSurface;
    QColor bgRaised;
    QColor bgPlate;

    // Borders
    QColor borderSubtle;
    QColor borderDefault;
    QColor borderStrong;
    QColor borderFocus;
    QColor borderError;

    // Text
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor textBright;
    QColor textOnAccent;

    // Accent
    QColor accent;
    QColor accentHover;
    QColor accentPressed;
    QColor accentSoft;

    // Signal status (reserved meaning)
    QColor statusLocked;
    QColor statusSearching;
    QColor statusLost;
};

/*! SatelliteDark palette. */
Palette darkPalette();

/*! SatelliteLight palette (sibling of Dark, surfaces tinted off-white). */
Palette lightPalette();

/*! Dispatch helper: `paletteFor(Theme::Light)` etc. */
Palette paletteFor(Theme theme);

}    // namespace gui::toolkit::theme

#endif    // GUI_TOOLKIT_THEME_PALETTE_HPP
