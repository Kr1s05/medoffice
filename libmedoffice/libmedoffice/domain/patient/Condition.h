#ifndef LIBMEDOFFICE_CONDITION_H
#define LIBMEDOFFICE_CONDITION_H
#include <QDate>
#include <QString>
namespace medoffice {
// start date can be unknown (invalid QDate)
class Condition {
public:
  Condition(const QString &description_arg, const QDate &start_date_arg)
      : description(validateDescription(description_arg)),
        start_date(start_date_arg) {}
  explicit Condition(const QString &description_arg)
      : Condition(description_arg, QDate::currentDate()) {}
  const QString &getDescription() const;
  const QDate &getStartDate() const;
  void setDescription(const QString &description_arg);
  void setStartDate(const QDate &start_date_arg);

private:
  static QString validateDescription(const QString &description_arg);
  QString description;
  QDate start_date;
};
} // namespace medoffice
#endif
