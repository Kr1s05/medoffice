#ifndef LIBMEDOFFICE_DOCTOR_H
#define LIBMEDOFFICE_DOCTOR_H
#include <libmedoffice/domain/Person.h>
#include <libmedoffice/domain/doctor/Specialty.h>
#include <libmedoffice/domain/doctor/WorkingHours.h>
#include <QString>
namespace medoffice {
class Doctor : public Person {
public:
  // loaded from the db, duration in minutes
  Doctor(qint64 id_arg, const QString &f_name_arg, const QString &m_name_arg,
         const QString &l_name_arg, const QString &phone_arg,
         const QString &address_arg, const QString &uin_arg,
         const Specialty &specialty_arg, int default_duration_arg);
  // new doctor, id 0 until saved
  Doctor(const QString &f_name_arg, const QString &m_name_arg,
         const QString &l_name_arg, const QString &phone_arg,
         const QString &address_arg, const QString &uin_arg,
         const Specialty &specialty_arg, int default_duration_arg)
      : Person(f_name_arg, m_name_arg, l_name_arg, phone_arg, address_arg),
        id(0), uin(validateUin(uin_arg)), specialty(specialty_arg),
        default_appointment_duration(
            validateAppointmentDuration(default_duration_arg)),
        working_hours() {}
  Doctor(const QString &f_name_arg, const QString &m_name_arg,
         const QString &l_name_arg, const QString &uin_arg,
         const Specialty &specialty_arg, int default_duration_arg)
      : Doctor(f_name_arg, m_name_arg, l_name_arg, QString(), QString(),
               uin_arg, specialty_arg, default_duration_arg) {}

  QString describe() const override;
  QString identifier() const override;

  // 0 = not saved yet
  qint64 getId() const;
  const QString &getUin() const;
  const Specialty &getSpecialty() const;
  int getDefaultAppointmentDuration() const;
  const WorkingHours &getWorkingHours() const;

  void setUin(const QString &uin_arg);
  void setSpecialty(const Specialty &specialty_arg);
  void setDefaultAppointmentDuration(int default_duration_arg);
  void setWorkingHours(const WorkingHours &working_hours_arg);

private:
  qint64 id;
  QString uin;
  Specialty specialty;
  int default_appointment_duration;
  WorkingHours working_hours;
  static QString validateUin(const QString &uin_arg);
  static int validateAppointmentDuration(int minutes);
};
} // namespace medoffice
#endif
