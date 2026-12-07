#ifndef LIBMEDOFFICE_READ_ONLY_RECORD_EXCEPTION_H
#define LIBMEDOFFICE_READ_ONLY_RECORD_EXCEPTION_H
#include <libmedoffice/exceptions/MedicalOfficeException.h>
namespace medoffice {

class ReadOnlyRecordException : public MedicalOfficeException {
public:
  explicit ReadOnlyRecordException(const QString &message_arg)
      : MedicalOfficeException(message_arg) {}
  ReadOnlyRecordException(const QString &message_arg, const QString &details_arg)
      : MedicalOfficeException(message_arg, details_arg) {}
};

} // namespace medoffice
#endif
