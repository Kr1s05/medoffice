#ifndef MEDOFFICE_COLORS_H
#define MEDOFFICE_COLORS_H
#include <QColor>
#include <QString>
namespace medoffice::gui {

// appointments outside working hours
inline const QColor outside_hours_color(0xff, 0xf0, 0xa0);
inline const QString allergy_style = QStringLiteral("color: #c00000");
} // namespace medoffice::gui
#endif
