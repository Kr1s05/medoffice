#include <libmedoffice/details/RecordId.h>
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/exceptions/SchedulingException.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

QDateTime Appointment::validateStart(const QDateTime &start_arg) {
  if (!start_arg.isValid()) {
    throw ValidationException(
        QStringLiteral("Невалидни дата и час на началото."));
  }
  return start_arg;
}

int Appointment::validateDuration(const QDateTime &start_arg, int minutes) {
  TimeInterval(start_arg.time(), 0, minutes);
  return minutes;
}

Appointment::Appointment(qint64 id_arg, qint64 patient_id_arg,
                         qint64 doctor_id_arg, const QDateTime &start_arg,
                         int duration_arg, Status status_arg,
                         const QDateTime &cancelled_at_arg)
    : id(validateRecordId(id_arg)),
      patient_id(validateRecordId(patient_id_arg)),
      doctor_id(validateRecordId(doctor_id_arg)),
      start(validateStart(start_arg)),
      duration(validateDuration(start_arg, duration_arg)), status(status_arg),
      cancelled_at(cancelled_at_arg) {}

Appointment::Appointment(qint64 patient_id_arg, qint64 doctor_id_arg,
                         const QDateTime &start_arg, int duration_arg)
    : id(0), patient_id(validateRecordId(patient_id_arg)),
      doctor_id(validateRecordId(doctor_id_arg)),
      start(validateStart(start_arg)),
      duration(validateDuration(start_arg, duration_arg)),
      status(Status::Active), cancelled_at() {}

qint64 Appointment::getId() const { return id; }
qint64 Appointment::getPatientId() const { return patient_id; }
qint64 Appointment::getDoctorId() const { return doctor_id; }
const QDateTime &Appointment::getStart() const { return start; }
int Appointment::getDuration() const { return duration; }
QDateTime Appointment::getEnd() const { return start.addSecs(duration * 60); }
TimeInterval Appointment::getInterval() const {
  return TimeInterval(start.time(), 0, duration);
}
Appointment::Status Appointment::getStatus() const { return status; }
const QDateTime &Appointment::getCancelledAt() const { return cancelled_at; }
bool Appointment::isActive() const { return status == Status::Active; }

bool Appointment::overlaps(const Appointment &other) const {
  return start.date() == other.start.date() &&
         getInterval().overlaps(other.getInterval());
}

bool Appointment::canBeCancelled() const {
  return isActive() && QDateTime::currentDateTime() < start;
}

bool Appointment::canBeRescheduled() const { return canBeCancelled(); }

void Appointment::reschedule(const QDateTime &start_arg, int duration_arg) {
  if (!isActive()) {
    throw SchedulingException(
        QStringLiteral("Отменен час не може да бъде преместен."), describe());
  }
  if (QDateTime::currentDateTime() >= start) {
    throw SchedulingException(
        QStringLiteral("Часът вече е започнал и не може да бъде преместен."),
        describe());
  }
  const QDateTime new_start = validateStart(start_arg);
  const int new_duration = validateDuration(new_start, duration_arg);
  start = new_start;
  duration = new_duration;
}

void Appointment::cancel() {
  if (status == Status::Cancelled) {
    throw SchedulingException(QStringLiteral("Часът вече е отменен."),
                              describe());
  }
  const QDateTime now = QDateTime::currentDateTime();
  if (now >= start) {
    throw SchedulingException(
        QStringLiteral("Часът вече е започнал и не може да бъде отменен."),
        describe());
  }
  status = Status::Cancelled;
  cancelled_at = now;
}

QString Appointment::describe() const {
  return QStringLiteral("%1, %2–%3")
      .arg(start.toString(QStringLiteral("dd.MM.yyyy")),
           start.toString(QStringLiteral("HH:mm")),
           getEnd().toString(QStringLiteral("HH:mm")));
}

} // namespace medoffice
