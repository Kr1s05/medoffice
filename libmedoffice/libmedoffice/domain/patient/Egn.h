#ifndef LIBMEDOFFICE_EGN_H
#define LIBMEDOFFICE_EGN_H
#include <libmedoffice/domain/patient/Sex.h>
#include <QDate>
#include <QString>
namespace medoffice {
class Egn {
public:
  explicit Egn(const QString &egn_arg) : egn(egn_arg) { validate(egn_arg); }
  const QString &getEgn() const;
  QDate getBirthDate() const;
  Sex getSex() const;

private:
  QString egn;
  static void validate(const QString &egn_arg);
};
} // namespace medoffice
#endif
