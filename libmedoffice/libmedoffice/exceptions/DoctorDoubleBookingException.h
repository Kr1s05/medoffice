#ifndef LIBMEDOFFICE_DOCTOR_DOUBLE_BOOKING_EXCEPTION_H
#define LIBMEDOFFICE_DOCTOR_DOUBLE_BOOKING_EXCEPTION_H
#include <libmedoffice/exceptions/SchedulingException.h>
namespace medoffice {

// the same doctor is double booked
class DoctorDoubleBookingException : public SchedulingException {
public:
  explicit DoctorDoubleBookingException(const QString &message_arg)
      : SchedulingException(message_arg) {}
  DoctorDoubleBookingException(const QString &message_arg,
                               const QString &details_arg)
      : SchedulingException(message_arg, details_arg) {}
};

} // namespace medoffice
#endif
