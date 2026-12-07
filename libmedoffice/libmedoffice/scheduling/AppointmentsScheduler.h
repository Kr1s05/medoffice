#ifndef LIBMEDOFFICE_APPOINTMENTS_SCHEDULER_H
#define LIBMEDOFFICE_APPOINTMENTS_SCHEDULER_H
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/doctor/TimeInterval.h>
#include <QDate>
#include <QDateTime>
#include <QList>
namespace medoffice {
class AppointmentsScheduler {
public:
  AppointmentsScheduler(const Doctor &doctor_arg,
                        const QList<Appointment> &appointments_arg)
      : doctor(doctor_arg), appointments(appointments_arg) {}
  explicit AppointmentsScheduler(const Doctor &doctor_arg)
      : AppointmentsScheduler(doctor_arg, QList<Appointment>()) {}

  const Doctor &getDoctor() const;
  const QList<Appointment> &getAppointments() const;

  QList<TimeInterval> getWorkingIntervals(const QDate &date) const;
  bool isFree(const QDate &date, const TimeInterval &interval) const;
  // throws DoctorDoubleBookingException on an overlap with the doctor
  void validateBooking(const Appointment &appointment) const;
  QList<TimeInterval> getFreeIntervals(const QDate &date) const;
  QList<Appointment> findOutsideWorkingHours() const;

private:
  Doctor doctor;
  QList<Appointment> appointments;
  QList<Appointment> doctorAppointmentsOn(const QDate &date) const;
};
} // namespace medoffice
#endif
