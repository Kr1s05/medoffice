#include <libmedoffice/details/RecordId.h>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/exceptions/ValidationException.h>
#include <algorithm>
namespace medoffice {

Doctor::Doctor(qint64 id_arg, const QString &f_name_arg,
               const QString &m_name_arg, const QString &l_name_arg,
               const QString &phone_arg, const QString &address_arg,
               const QString &uin_arg, const Specialty &specialty_arg,
               int default_duration_arg)
    : Person(f_name_arg, m_name_arg, l_name_arg, phone_arg, address_arg),
      id(validateRecordId(id_arg)), uin(validateUin(uin_arg)),
      specialty(specialty_arg),
      default_appointment_duration(
          validateAppointmentDuration(default_duration_arg)),
      working_hours() {}

QString Doctor::validateUin(const QString &uin_arg) {
  if (uin_arg.size() != 10 ||
      !std::all_of(uin_arg.cbegin(), uin_arg.cend(),
                   [](QChar c) { return c.isDigit(); })) {
    throw ValidationException(
        QStringLiteral("УИН трябва да съдържа точно 10 цифри."), uin_arg);
  }
  return uin_arg;
}

int Doctor::validateAppointmentDuration(int minutes) {
  if (minutes <= 0 || minutes >= 24 * 60) {
    throw ValidationException(
        QStringLiteral(
            "Продължителността на час трябва да е от 1 до 1439 минути."),
        QString::number(minutes));
  }
  return minutes;
}

QString Doctor::describe() const {
  return QStringLiteral("д-р %1, УИН %2, специалност %3")
      .arg(getFullName(), uin, specialty.getName());
}

QString Doctor::identifier() const { return uin; }

qint64 Doctor::getId() const { return id; }

const QString &Doctor::getUin() const { return uin; }
const Specialty &Doctor::getSpecialty() const { return specialty; }
int Doctor::getDefaultAppointmentDuration() const {
  return default_appointment_duration;
}
const WorkingHours &Doctor::getWorkingHours() const { return working_hours; }

void Doctor::setUin(const QString &uin_arg) { uin = validateUin(uin_arg); }
void Doctor::setSpecialty(const Specialty &specialty_arg) {
  specialty = specialty_arg;
}
void Doctor::setDefaultAppointmentDuration(int default_duration_arg) {
  default_appointment_duration =
      validateAppointmentDuration(default_duration_arg);
}
void Doctor::setWorkingHours(const WorkingHours &working_hours_arg) {
  working_hours = working_hours_arg;
}

} // namespace medoffice
