#ifndef LIBMEDOFFICE_MEDICAL_OFFICE_EXCEPTION_H
#define LIBMEDOFFICE_MEDICAL_OFFICE_EXCEPTION_H
#include <QString>
#include <stdexcept>
namespace medoffice {

// base of all library exceptions
class MedicalOfficeException : public std::runtime_error {
public:
  // short message for the user
  const QString &getMessage() const { return message; }
  // extra info, can be empty
  const QString &getDetails() const { return details; }

protected:
  explicit MedicalOfficeException(const QString &message_arg)
      : MedicalOfficeException(message_arg, QString()) {}
  MedicalOfficeException(const QString &message_arg,
                         const QString &details_arg)
      : std::runtime_error(message_arg.toStdString()), message(message_arg),
        details(details_arg) {}

private:
  QString message, details;
};

} // namespace medoffice
#endif
