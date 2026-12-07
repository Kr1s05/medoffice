#ifndef LIBMEDOFFICE_APPOINTMENT_H
#define LIBMEDOFFICE_APPOINTMENT_H
#include <libmedoffice/domain/doctor/TimeInterval.h>
#include <QDateTime>
#include <QString>
namespace medoffice {
// one visit of a patient at a doctor
class Appointment {
public:
  enum class Status { Active, Cancelled };
  // loaded from the db, duration in minutes
  Appointment(qint64 id_arg, qint64 patient_id_arg, qint64 doctor_id_arg,
              const QDateTime &start_arg, int duration_arg, Status status_arg,
              const QDateTime &cancelled_at_arg);
  // new booking, not saved yet
  Appointment(qint64 patient_id_arg, qint64 doctor_id_arg,
              const QDateTime &start_arg, int duration_arg);

  // 0 until saved
  qint64 getId() const;
  qint64 getPatientId() const;
  qint64 getDoctorId() const;
  const QDateTime &getStart() const;
  int getDuration() const;
  QDateTime getEnd() const;
  TimeInterval getInterval() const;
  Status getStatus() const;
  // invalid while still active
  const QDateTime &getCancelledAt() const;
  bool isActive() const;

  // touching appointments don't count as overlapping
  bool overlaps(const Appointment &other) const;
  // active and not started yet
  bool canBeCancelled() const;
  // throws SchedulingException if already cancelled or started
  void cancel();
  // same rules as canBeCancelled()
  bool canBeRescheduled() const;
  void reschedule(const QDateTime &start_arg, int duration_arg);
  // e.g. "20.11.2026, 10:00–10:20"
  QString describe() const;

private:
  qint64 id, patient_id, doctor_id;
  QDateTime start;
  int duration;
  Status status;
  QDateTime cancelled_at;
  static QDateTime validateStart(const QDateTime &start_arg);
  static int validateDuration(const QDateTime &start_arg, int minutes);
};
} // namespace medoffice
#endif
