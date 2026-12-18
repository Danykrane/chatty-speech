#ifndef GUI_TOOLKIT_THEME_LOADER_HPP
#define GUI_TOOLKIT_THEME_LOADER_HPP

#include <QString>

class QApplication;
class QVariant;
class QWidget;

namespace gui::toolkit::theme {

/*!
 * Loads an application-wide stylesheet (one of the Satellite* themes)
 * from the embedded Qt resource bundle and applies it to the running
 * QApplication.
 *
 * Two variants ship with the library: "SatelliteDark" (default) and
 * "SatelliteLight", each backed by its own QRC under
 * `:/themes/<name>/{fonts,style}.qss`. Pick the variant at startup via
 * `apply(app, "SatelliteLight")` or read it back later via
 * `stylesheet("SatelliteDark")` to feed a per-widget setStyleSheet.
 *
 * Property tags consumed by the stylesheet (see colors.md next to each
 * theme for the full list) are applied via setStyleTag/setSignalState
 * helpers below. These helpers also re-polish the widget so the QSS
 * engine re-evaluates selectors when the property changes while the
 * widget is already shown.
 */
class ThemeLoader {
public:
    ThemeLoader() = delete;

    /*! Default theme name (Dark). */
    static QString darkThemeName();

    /*! Light theme name. */
    static QString lightThemeName();

    /*!
     * Apply the named Satellite* stylesheet to the running QApplication.
     * Returns false if the resource bundle could not be opened (build
     * misconfiguration); the app stays usable with the default Qt look.
     */
    static bool apply(QApplication &application, const QString &themeName = darkThemeName());

    /*!
     * Return the concatenated fonts.qss + style.qss for the named theme.
     * Empty string if the resource is missing. Useful for widgets that
     * call setStyleSheet() themselves (e.g. GeneralContainerWindow's
     * frameless main window).
     */
    static QString stylesheet(const QString &themeName);

    /*!
     * Set a styling property (e.g. "styleTag", "kind", "signalState") on
     * a widget and re-polish so the stylesheet picks up the change at
     * runtime. Equivalent to widget->setProperty(...) + style->polish().
     */
    static void setStyleProperty(QWidget *widget, const char *name, const QVariant &value);

    /*!
     * Convenience: same as setStyleProperty(widget, "styleTag", tag).
     * Use "primary", "secondary", "danger", or "ghost" — see colors.md.
     */
    static void setStyleTag(QWidget *widget, const QString &tag);

    /*!
     * Convenience: same as setStyleProperty(widget, "signalState", state).
     * Use "locked", "searching", or "lost".
     */
    static void setSignalState(QWidget *widget, const QString &state);
};

}    // namespace gui::toolkit::theme

#endif    // GUI_TOOLKIT_THEME_LOADER_HPP
