#include <libmedoffice/details/RecordId.h>
#include <libmedoffice/domain/patient/Patient.h>

#include <libmedoffice/exceptions/ValidationException.h>

#include <QStringList>

namespace medoffice {
namespace {

void checkIndex(qsizetype index, qsizetype size) {
  if (index < 0 || index >= size) {
    throw ValidationException(QStringLiteral("Няма запис с такъв номер в списъка."));
  }
}

} // namespace

Patient::Patient(qint64 id_arg, const QString &f_name_arg,
                 const QString &m_name_arg, const QString &l_name_arg,
                 const QString &phone_arg, const QString &address_arg,
                 const Egn &egn_arg)
    : Person(f_name_arg, m_name_arg, l_name_arg, phone_arg, address_arg),
      id(validateRecordId(id_arg)), egn(egn_arg), allergies(), conditions() {}

QString Patient::describe() const {
  QString text =
      QStringLiteral("%1, ЕГН %2, %3 г.")
          .arg(getFullName(), identifier())
          .arg(getAgeOnDate(QDate::currentDate()));
  if (!allergies.isEmpty()) {
    QStringList allergens;
    for (const Allergy &allergy : allergies) {
      allergens.append(allergy.getAllergen());
    }
    text +=
        QStringLiteral(", алергии: ") + allergens.join(QStringLiteral(", "));
  }
  return text;
}

QString Patient::identifier() const { return egn.getEgn(); }

qint64 Patient::getId() const { return id; }

QDate Patient::getBirthDate() const { return egn.getBirthDate(); }

int Patient::getAgeOnDate(const QDate &date_arg) const {
  const QDate birth = getBirthDate();
  if (date_arg < birth) {
    throw ValidationException(QStringLiteral("Датата е преди датата на раждане."));
  }
  int age = date_arg.year() - birth.year();
  if (date_arg.month() < birth.month() ||
      (date_arg.month() == birth.month() && date_arg.day() < birth.day())) {
    --age;
  }
  return age;
}

Sex Patient::getSex() const { return egn.getSex(); }

void Patient::setEgn(const Egn &egn_arg) { egn = egn_arg; }

const QList<Allergy> &Patient::getAllergies() const { return allergies; }

void Patient::addAllergy(const Allergy &allergy_arg) {
  allergies.append(allergy_arg);
}

void Patient::updateAllergy(qsizetype index, const Allergy &allergy_arg) {
  checkIndex(index, allergies.size());
  allergies[index] = allergy_arg;
}

void Patient::removeAllergy(qsizetype index) {
  checkIndex(index, allergies.size());
  allergies.removeAt(index);
}

const QList<Condition> &Patient::getConditions() const { return conditions; }

void Patient::addCondition(const Condition &condition_arg) {
  conditions.append(condition_arg);
}

void Patient::updateCondition(qsizetype index, const Condition &condition_arg) {
  checkIndex(index, conditions.size());
  conditions[index] = condition_arg;
}

void Patient::removeCondition(qsizetype index) {
  checkIndex(index, conditions.size());
  conditions.removeAt(index);
}

} // namespace medoffice
