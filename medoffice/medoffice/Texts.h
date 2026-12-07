#ifndef MEDOFFICE_TEXTS_H
#define MEDOFFICE_TEXTS_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/doctor/TimeInterval.h>
#include <libmedoffice/domain/patient/Allergy.h>
#include <libmedoffice/domain/patient/Condition.h>
#include <libmedoffice/domain/patient/Patient.h>
#include <libmedoffice/domain/patient/Sex.h>
#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTime>
namespace medoffice::gui {

QString dateText(const QDate &date);
QString timeText(const QTime &time);
QString dateTimeText(const QDateTime &date_time);
QString intervalText(const TimeInterval &interval);
QString dayText(Qt::DayOfWeek day);
QString sexText(Sex sex);
QString severityText(Allergy::Severity severity);
QString allergyText(const Allergy &allergy);
// "пеницилин (тежка), полен (лека)", empty if none
QString allergiesText(const Patient &patient);
QString conditionText(const Condition &condition);
QString patientText(const Patient &patient);
QString doctorText(const Doctor &doctor);
} // namespace medoffice::gui
#endif
