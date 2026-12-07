#ifndef LIBMEDOFFICE_VALIDATION_EXCEPTION_H
#define LIBMEDOFFICE_VALIDATION_EXCEPTION_H
#include <libmedoffice/exceptions/MedicalOfficeException.h>
namespace medoffice {

// bad input like a wrong ЕГН, УИН or МКБ code
class ValidationException : public MedicalOfficeException {
public:
  explicit ValidationException(const QString &message_arg)
      : MedicalOfficeException(message_arg) {}
  ValidationException(const QString &message_arg, const QString &details_arg)
      : MedicalOfficeException(message_arg, details_arg) {}
};

} // namespace medoffice
#endif
