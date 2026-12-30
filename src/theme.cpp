#include "theme.h"

#include <tk/ui/style.h>

#include <QApplication>
#include <QSettings>

namespace glate {

namespace {

constexpr auto kModeKey = "theme/mode"; // system | light | dark
constexpr auto kTextSizeKey = "theme/textSize";

QString nameOf(tk::ui::Theme theme) {
  switch (theme) {
  case tk::ui::Theme::Light:
    return QStringLiteral("light");
  case tk::ui::Theme::Dark:
    return QStringLiteral("dark");
  case tk::ui::Theme::System:
    break;
  }
  return QStringLiteral("system");
}

tk::ui::Theme themeOf(const QString &name) {
  if (name == QLatin1String("light"))
    return tk::ui::Theme::Light;
  if (name == QLatin1String("dark"))
    return tk::ui::Theme::Dark;
  return tk::ui::Theme::System;
}

} // namespace

void applyTheme(QApplication &app) {
  QSettings settings;
  // Before 4.6 the choice had another key.
  if (!settings.contains(kModeKey))
    settings.setValue(kModeKey,
                      nameOf(themeOf(settings.value("appearance/mode").toString())));
  for (const char *old : {"appearance/skin", "appearance/mode", "appearance/accent"})
    settings.remove(old);

  tk::ui::Config config;
  config.appName = QStringLiteral("Glate");
  config.brand.brand = QColor(0x1C71D8);
  config.brand.brandOnDark = QColor(0x62A0EA);
  config.mood = tk::ui::Mood::Refined;
  config.storeTheme = [](tk::ui::Theme theme) {
    QSettings().setValue(kModeKey, nameOf(theme));
  };
  config.storeTextSize = [](qreal size) { QSettings().setValue(kTextSizeKey, size); };
  tk::ui::init(app, config);
  tk::ui::setTheme(themeOf(settings.value(kModeKey).toString()));
  tk::ui::setTextSize(settings.value(kTextSizeKey, 1.0).toDouble());
}

} // namespace glate
