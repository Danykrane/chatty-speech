#include "Palette.hpp"

#include <QStringView>

namespace gui::toolkit::theme {
namespace {

// All hex tokens live here as constexpr string_views so the two
// factories below stay readable and so the grep against the QSS
// hex literals is mechanical: change the token here, then change the
// matching hex in resources/themes/<variant>/style.qss + colors.md.
//
// Dark and light token names mirror each other 1:1.

namespace dark {
constexpr QLatin1String kBgBase {"#0A0E14"};
constexpr QLatin1String kBgSurface {"#13171F"};
constexpr QLatin1String kBgRaised {"#1B2230"};
constexpr QLatin1String kBgPlate {"#04060A"};

constexpr QLatin1String kBorderSubtle {"#222936"};
constexpr QLatin1String kBorderDefault {"#2A3142"};
constexpr QLatin1String kBorderStrong {"#3D4658"};
constexpr QLatin1String kBorderFocus {"#26C6DA"};
constexpr QLatin1String kBorderError {"#EF5350"};

constexpr QLatin1String kTextPrimary {"#E6E1CF"};
constexpr QLatin1String kTextSecondary {"#A0A4B0"};
constexpr QLatin1String kTextMuted {"#5A6072"};
constexpr QLatin1String kTextBright {"#F2F6FC"};
constexpr QLatin1String kTextOnAccent {"#04060A"};

constexpr QLatin1String kAccent {"#26C6DA"};
constexpr QLatin1String kAccentHover {"#4DD0E1"};
constexpr QLatin1String kAccentPressed {"#0097A7"};
constexpr QLatin1String kAccentSoft {"#1E3A5F"};

constexpr QLatin1String kStatusLocked {"#66BB6A"};
constexpr QLatin1String kStatusSearching {"#FFB300"};
constexpr QLatin1String kStatusLost {"#EF5350"};
}    // namespace dark

namespace light {
constexpr QLatin1String kBgBase {"#E8EDF3"};
constexpr QLatin1String kBgSurface {"#F4F6FA"};
constexpr QLatin1String kBgRaised {"#E8EDF3"};
constexpr QLatin1String kBgPlate {"#F4F6FA"};

constexpr QLatin1String kBorderSubtle {"#D3D8E0"};
constexpr QLatin1String kBorderDefault {"#B5BCC6"};
constexpr QLatin1String kBorderStrong {"#8C97A8"};
constexpr QLatin1String kBorderFocus {"#0E7F92"};
constexpr QLatin1String kBorderError {"#C8362E"};

constexpr QLatin1String kTextPrimary {"#1A2333"};
constexpr QLatin1String kTextSecondary {"#5B6573"};
constexpr QLatin1String kTextMuted {"#97A0AE"};
constexpr QLatin1String kTextBright {"#1A2333"};
constexpr QLatin1String kTextOnAccent {"#FFFFFF"};

constexpr QLatin1String kAccent {"#0E7F92"};
constexpr QLatin1String kAccentHover {"#129AB0"};
constexpr QLatin1String kAccentPressed {"#095969"};
constexpr QLatin1String kAccentSoft {"#CFE7EB"};

constexpr QLatin1String kStatusLocked {"#1B7A1B"};
constexpr QLatin1String kStatusSearching {"#B26800"};
constexpr QLatin1String kStatusLost {"#C8362E"};
}    // namespace light

}    // namespace

Palette darkPalette() {
    return Palette {
            .bgBase = QColor(dark::kBgBase),
            .bgSurface = QColor(dark::kBgSurface),
            .bgRaised = QColor(dark::kBgRaised),
            .bgPlate = QColor(dark::kBgPlate),

            .borderSubtle = QColor(dark::kBorderSubtle),
            .borderDefault = QColor(dark::kBorderDefault),
            .borderStrong = QColor(dark::kBorderStrong),
            .borderFocus = QColor(dark::kBorderFocus),
            .borderError = QColor(dark::kBorderError),

            .textPrimary = QColor(dark::kTextPrimary),
            .textSecondary = QColor(dark::kTextSecondary),
            .textMuted = QColor(dark::kTextMuted),
            .textBright = QColor(dark::kTextBright),
            .textOnAccent = QColor(dark::kTextOnAccent),

            .accent = QColor(dark::kAccent),
            .accentHover = QColor(dark::kAccentHover),
            .accentPressed = QColor(dark::kAccentPressed),
            .accentSoft = QColor(dark::kAccentSoft),

            .statusLocked = QColor(dark::kStatusLocked),
            .statusSearching = QColor(dark::kStatusSearching),
            .statusLost = QColor(dark::kStatusLost),
    };
}

Palette lightPalette() {
    return Palette {
            .bgBase = QColor(light::kBgBase),
            .bgSurface = QColor(light::kBgSurface),
            .bgRaised = QColor(light::kBgRaised),
            .bgPlate = QColor(light::kBgPlate),

            .borderSubtle = QColor(light::kBorderSubtle),
            .borderDefault = QColor(light::kBorderDefault),
            .borderStrong = QColor(light::kBorderStrong),
            .borderFocus = QColor(light::kBorderFocus),
            .borderError = QColor(light::kBorderError),

            .textPrimary = QColor(light::kTextPrimary),
            .textSecondary = QColor(light::kTextSecondary),
            .textMuted = QColor(light::kTextMuted),
            .textBright = QColor(light::kTextBright),
            .textOnAccent = QColor(light::kTextOnAccent),

            .accent = QColor(light::kAccent),
            .accentHover = QColor(light::kAccentHover),
            .accentPressed = QColor(light::kAccentPressed),
            .accentSoft = QColor(light::kAccentSoft),

            .statusLocked = QColor(light::kStatusLocked),
            .statusSearching = QColor(light::kStatusSearching),
            .statusLost = QColor(light::kStatusLost),
    };
}

Palette paletteFor(const Theme theme) {
    switch (theme) {
        case Theme::Dark:
            return darkPalette();
        case Theme::Light:
            return lightPalette();
    }
    return darkPalette();
}

}    // namespace gui::toolkit::theme
