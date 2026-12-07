#ifndef LIBMEDOFFICE_TASK_EXCEPTION_H
#define LIBMEDOFFICE_TASK_EXCEPTION_H
#include <libmedoffice/exceptions/MedicalOfficeException.h>
namespace medoffice {

// e.g. a second task while one is running, or a failed import
class TaskException : public MedicalOfficeException {
public:
  explicit TaskException(const QString &message_arg)
      : MedicalOfficeException(message_arg) {}
  TaskException(const QString &message_arg, const QString &details_arg)
      : MedicalOfficeException(message_arg, details_arg) {}
};

} // namespace medoffice
#endif
