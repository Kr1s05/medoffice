#include <medoffice/Texts.h>
#include <QStringList>
namespace medoffice::gui {

QString dateText(const QDate &date) {
  return date.toString(QStringLiteral("dd.MM.yyyy"));
}

QString timeText(const QTime &time) {
  return time.toString(QStringLiteral("HH:mm"));
}

QString dateTimeText(const QDateTime &date_time) {
  return date_time.toString(QStringLiteral("dd.MM.yyyy HH:mm"));
}

QString intervalText(const TimeInterval &interval) {
  return timeText(interval.getStart()) + QStringLiteral("–") +
         timeText(interval.getEnd());
}

QString dayText(Qt::DayOfWeek day) {
  switch (day) {
  case Qt::Monday:
    return QStringLiteral("понеделник");
  case Qt::Tuesday:
    return QStringLiteral("вторник");
  case Qt::Wednesday:
    return QStringLiteral("сряда");
  case Qt::Thursday:
    return QStringLiteral("четвъртък");
  case Qt::Friday:
    return QStringLiteral("петък");
  case Qt::Saturday:
    return QStringLiteral("събота");
  case Qt::Sunday:
    return QStringLiteral("неделя");
  }
  return QString();
}

QString sexText(Sex sex) {
  return sex == Sex::Male ? QStringLiteral("мъж") : QStringLiteral("жена");
}

QString severityText(Allergy::Severity severity) {
  switch (severity) {
  case Allergy::Severity::Mild:
    return QStringLiteral("лека");
  case Allergy::Severity::Moderate:
    return QStringLiteral("умерена");
  case Allergy::Severity::Severe:
    return QStringLiteral("тежка");
  }
  return QString();
}

QString allergyText(const Allergy &allergy) {
  return QStringLiteral("%1 (%2)").arg(allergy.getAllergen(),
                                       severityText(allergy.getSeverity()));
}

QString allergiesText(const Patient &patient) {
  QStringList texts;
  for (const Allergy &allergy : patient.getAllergies()) {
    texts.append(allergyText(allergy));
  }
  return texts.join(QStringLiteral(", "));
}

QString conditionText(const Condition &condition) {
  if (!condition.getStartDate().isValid()) {
    return condition.getDescription();
  }
  return QStringLiteral("%1, от %2")
      .arg(condition.getDescription(), dateText(condition.getStartDate()));
}

QString patientText(const Patient &patient) {
  return QStringLiteral("%1, ЕГН %2")
      .arg(patient.getFullName(), patient.identifier());
}

QString doctorText(const Doctor &doctor) {
  return QStringLiteral("д-р %1 (%2)")
      .arg(doctor.getFullName(), doctor.getSpecialty().getName());
}

} // namespace medoffice::gui
