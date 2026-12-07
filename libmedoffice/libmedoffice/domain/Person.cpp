#include <libmedoffice/domain/Person.h>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {

QString Person::validateFirstName(const QString &f_name_arg) {
  const QString name = f_name_arg.trimmed();
  if (name.isEmpty()) {
    throw ValidationException(QStringLiteral("Името е задължително."));
  }
  return name;
}

QString Person::validateMiddleName(const QString &m_name_arg) {
  const QString name = m_name_arg.trimmed();
  if (name.isEmpty()) {
    throw ValidationException(QStringLiteral("Презимето е задължително."));
  }
  return name;
}

QString Person::validateLastName(const QString &l_name_arg) {
  const QString name = l_name_arg.trimmed();
  if (name.isEmpty()) {
    throw ValidationException(QStringLiteral("Фамилията е задължителна."));
  }
  return name;
}

const QString &Person::getFirstName() const { return first_name; }
const QString &Person::getMiddleName() const { return middle_name; }
const QString &Person::getLastName() const { return last_name; }
const QString &Person::getPhone() const { return phone; }
const QString &Person::getAddress() const { return address; }

QString Person::getFullName() const {
  return first_name + QLatin1Char(' ') + middle_name + QLatin1Char(' ') +
         last_name;
}

void Person::setFirstName(const QString &f_name_arg) {
  first_name = validateFirstName(f_name_arg);
}
void Person::setMiddleName(const QString &m_name_arg) {
  middle_name = validateMiddleName(m_name_arg);
}
void Person::setLastName(const QString &l_name_arg) {
  last_name = validateLastName(l_name_arg);
}
void Person::setPhone(const QString &phone_arg) { phone = phone_arg; }
void Person::setAddress(const QString &address_arg) {
  address = address_arg;
}

} // namespace medoffice
