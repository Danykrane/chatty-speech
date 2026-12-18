#include "ThemeLoader.hpp"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFontDatabase>
#include <QIODevice>
#include <QMenu>
#include <QStringList>
#include <QStyle>
#include <QVariant>
#include <QWidget>

// AUTORCC compiles SatelliteDark.qrc / SatelliteLight.qrc into
// translation units that statically register the resources. When this
// code lives in a static library, the linker may strip those registrars
// unless something references them — Q_INIT_RESOURCE in
// ThemeLoader::apply forces both links and is safe to call more than
// once.
//
// The two helpers below MUST live at file scope (outside any namespace),
// because Q_INIT_RESOURCE expands to `extern int qInitResources_X();`
// followed by a call — and that extern must be declared in the global
// namespace so the linker can resolve to AUTORCC's generated symbol.
// Placing the macro inside an anonymous namespace mangles the extern
// and breaks linking.
static void initSatelliteDarkResource() {
    Q_INIT_RESOURCE(SatelliteDark);
}
static void initSatelliteLightResource() {
    Q_INIT_RESOURCE(SatelliteLight);
}
static void initNotoSansResource() {
    Q_INIT_RESOURCE(noto_sans);
}

namespace gui::toolkit::theme {
namespace {

QString readResource(const QString &resourcePath) {
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

void initResources() {
    initSatelliteDarkResource();
    initSatelliteLightResource();
    initNotoSansResource();
}

// Qt draws menu popups as opaque rectangles, so a QSS `border-radius` alone
// leaves the four corners square (they keep showing the window background).
// Making the popup background translucent lets the rounded QSS fill define the
// visible shape, which gives genuinely rounded menus on Windows, Linux and
// macOS alike. The attribute must be set before the native window is created —
// QEvent::Polish is delivered before the first show, which is early enough.
class RoundedPopupFilter final : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::Polish) {
            if (auto *const widget = qobject_cast<QWidget *>(watched); qobject_cast<QMenu *>(widget) != nullptr) {
                widget->setAttribute(Qt::WA_TranslucentBackground, true);
            }
        }
        return QObject::eventFilter(watched, event);
    }
};

// Install the rounded-popup filter on the application exactly once. Installed on
// the QApplication instance it sees events for every object, so newly created
// context menus and tooltips are caught automatically.
void installRoundedPopupFilter(QApplication &application) {
    static RoundedPopupFilter *filter = nullptr;
    if (filter == nullptr) {
        filter = new RoundedPopupFilter(&application);
        application.installEventFilter(filter);
    }
}

// Register the bundled Noto Sans SemiCondensed family with QFontDatabase
void registerBundledFonts() {
    static bool registered = false;
    if (registered) {
        return;
    }
    registered = true;

    const QStringList faces {
            QStringLiteral(":/fonts/noto_sans/NotoSans_SemiCondensed-Regular.ttf"),
            QStringLiteral(":/fonts/noto_sans/NotoSans_SemiCondensed-Medium.ttf"),
            QStringLiteral(":/fonts/noto_sans/NotoSans_SemiCondensed-SemiBold.ttf"),
            QStringLiteral(":/fonts/noto_sans/NotoSans_SemiCondensed-Bold.ttf"),
    };
    for (const auto &face : faces) {
        QFontDatabase::addApplicationFont(face);
    }
}

}    // namespace

QString ThemeLoader::darkThemeName() {
    return QStringLiteral("SatelliteDark");
}

QString ThemeLoader::lightThemeName() {
    return QStringLiteral("SatelliteLight");
}

QString ThemeLoader::stylesheet(const QString &themeName) {
    initResources();
    registerBundledFonts();
    const QString prefix = QStringLiteral(":/themes/%1/").arg(themeName);
    const QString fonts = readResource(prefix + QStringLiteral("fonts.qss"));
    const QString styles = readResource(prefix + QStringLiteral("style.qss"));
    if (styles.isEmpty()) {
        return {};
    }
    // Concatenate so fonts apply first (lower specificity) and the main
    // style.qss can still override individual sizes per component.
    return fonts + QStringLiteral("\n") + styles;
}

bool ThemeLoader::apply(QApplication &application, const QString &themeName) {
    const QString sheet = stylesheet(themeName);
    if (sheet.isEmpty()) {
        // Resource bundle missing — leave the default look in place.
        return false;
    }
    application.setStyleSheet(sheet);
    installRoundedPopupFilter(application);
    return true;
}

void ThemeLoader::setStyleProperty(QWidget *const widget, const char *const name, const QVariant &value) {
    if (widget == nullptr || name == nullptr) {
        return;
    }
    widget->setProperty(name, value);

    // Re-polish so the QSS engine picks up the new property value on a
    // widget that is already visible. Without this, setProperty() only
    // affects subsequent show()s.
    if (QStyle *const style = widget->style(); style != nullptr) {
        style->unpolish(widget);
        style->polish(widget);
    }
    widget->update();
}

void ThemeLoader::setStyleTag(QWidget *const widget, const QString &tag) {
    setStyleProperty(widget, "styleTag", QVariant(tag));
}

void ThemeLoader::setSignalState(QWidget *const widget, const QString &state) {
    setStyleProperty(widget, "signalState", QVariant(state));
}

}    // namespace gui::toolkit::theme
