#ifndef LIBMEDOFFICE_PERSISTENCE_EXCEPTION_H
#define LIBMEDOFFICE_PERSISTENCE_EXCEPTION_H
#include <libmedoffice/exceptions/MedicalOfficeException.h>
namespace medoffice {

class PersistenceException : public MedicalOfficeException {
public:
  explicit PersistenceException(const QString &message_arg)
      : MedicalOfficeException(message_arg) {}
  PersistenceException(const QString &message_arg, const QString &details_arg)
      : MedicalOfficeException(message_arg, details_arg) {}
};

} // namespace medoffice
#endif
