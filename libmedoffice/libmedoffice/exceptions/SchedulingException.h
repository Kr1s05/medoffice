#ifndef LIBMEDOFFICE_SCHEDULING_EXCEPTION_H
#define LIBMEDOFFICE_SCHEDULING_EXCEPTION_H
#include <libmedoffice/exceptions/MedicalOfficeException.h>
namespace medoffice {

class SchedulingException : public MedicalOfficeException {
public:
  explicit SchedulingException(const QString &message_arg)
      : MedicalOfficeException(message_arg) {}
  SchedulingException(const QString &message_arg, const QString &details_arg)
      : MedicalOfficeException(message_arg, details_arg) {}
};

} // namespace medoffice
#endif
