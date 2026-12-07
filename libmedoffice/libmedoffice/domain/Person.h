#ifndef LIBMEDOFFICE_PERSON_H
#define LIBMEDOFFICE_PERSON_H
#include <QString>
namespace medoffice {
// phone and address are optional
class Person {
public:
  virtual QString describe() const = 0;
  virtual QString identifier() const = 0;

  const QString &getFirstName() const;
  const QString &getMiddleName() const;
  const QString &getLastName() const;
  const QString &getPhone() const;
  const QString &getAddress() const;
  QString getFullName() const;

  // these throw ValidationException on an empty name
  void setFirstName(const QString &f_name_arg);
  void setMiddleName(const QString &m_name_arg);
  void setLastName(const QString &l_name_arg);
  void setPhone(const QString &phone_arg);
  void setAddress(const QString &address_arg);

  virtual ~Person() = default;

protected:
  Person(const QString &f_name_arg, const QString &m_name_arg,
         const QString &l_name_arg, const QString &phone_arg,
         const QString &address_arg)
      : first_name(validateFirstName(f_name_arg)),
        middle_name(validateMiddleName(m_name_arg)),
        last_name(validateLastName(l_name_arg)), phone(phone_arg),
        address(address_arg) {}
  Person(const QString &f_name_arg, const QString &m_name_arg,
         const QString &l_name_arg)
      : Person(f_name_arg, m_name_arg, l_name_arg, QString(), QString()) {}

private:
  QString first_name, middle_name, last_name, phone, address;
  static QString validateFirstName(const QString &f_name_arg);
  static QString validateMiddleName(const QString &m_name_arg);
  static QString validateLastName(const QString &l_name_arg);
};
} // namespace medoffice
#endif
