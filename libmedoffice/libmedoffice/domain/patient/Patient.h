#ifndef LIBMEDOFFICE_PATIENT_H
#define LIBMEDOFFICE_PATIENT_H
#include <libmedoffice/domain/Person.h>
#include <libmedoffice/domain/patient/Allergy.h>
#include <libmedoffice/domain/patient/Condition.h>
#include <libmedoffice/domain/patient/Egn.h>
#include <libmedoffice/domain/patient/Sex.h>
#include <QDate>
#include <QList>
#include <QString>
namespace medoffice {
class Patient : public Person {
public:
  // loaded from the db
  Patient(qint64 id_arg, const QString &f_name_arg, const QString &m_name_arg,
          const QString &l_name_arg, const QString &phone_arg,
          const QString &address_arg, const Egn &egn_arg);
  // new patient, id 0
  Patient(const QString &f_name_arg, const QString &m_name_arg,
          const QString &l_name_arg, const QString &phone_arg,
          const QString &address_arg, const Egn &egn_arg)
      : Person(f_name_arg, m_name_arg, l_name_arg, phone_arg, address_arg),
        id(0), egn(egn_arg), allergies(), conditions() {}
  Patient(const QString &f_name_arg, const QString &m_name_arg,
          const QString &l_name_arg, const Egn &egn_arg)
      : Person(f_name_arg, m_name_arg, l_name_arg), id(0), egn(egn_arg),
        allergies(), conditions() {}

  QString describe() const override;
  QString identifier() const override;

  // 0 until saved, no setter
  qint64 getId() const;
  QDate getBirthDate() const;
  int getAgeOnDate(const QDate &date_arg) const;
  Sex getSex() const;
  void setEgn(const Egn &egn_arg);

  const QList<Allergy> &getAllergies() const;
  void addAllergy(const Allergy &allergy_arg);
  void updateAllergy(qsizetype index, const Allergy &allergy_arg);
  void removeAllergy(qsizetype index);

  const QList<Condition> &getConditions() const;
  void addCondition(const Condition &condition_arg);
  void updateCondition(qsizetype index, const Condition &condition_arg);
  void removeCondition(qsizetype index);

private:
  qint64 id;
  Egn egn;
  QList<Allergy> allergies;
  QList<Condition> conditions;
};
} // namespace medoffice
#endif
