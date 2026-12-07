#include <medoffice/Texts.h>
#include <medoffice/models/PatientTableModel.h>
#include <QDate>
namespace medoffice::gui {
namespace {

namespace column {
enum : int { egn, first_name, middle_name, last_name, age, sex, phone, count };
} // namespace column

} // namespace

PatientTableModel::PatientTableModel(QObject *parent)
    : QAbstractTableModel(parent), patients() {}

int PatientTableModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : patients.size();
}

int PatientTableModel::columnCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : column::count;
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || role != Qt::DisplayRole) {
    return QVariant();
  }
  const Patient &patient = patients.at(index.row());
  switch (index.column()) {
  case column::egn:
    return patient.identifier();
  case column::first_name:
    return patient.getFirstName();
  case column::middle_name:
    return patient.getMiddleName();
  case column::last_name:
    return patient.getLastName();
  case column::age:
    return patient.getAgeOnDate(QDate::currentDate());
  case column::sex:
    return sexText(patient.getSex());
  case column::phone:
    return patient.getPhone();
  }
  return QVariant();
}

QVariant PatientTableModel::headerData(int section,
                                       Qt::Orientation orientation,
                                       int role) const {
  if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
    return QVariant();
  }
  switch (section) {
  case column::egn:
    return QStringLiteral("ЕГН");
  case column::first_name:
    return QStringLiteral("Име");
  case column::middle_name:
    return QStringLiteral("Презиме");
  case column::last_name:
    return QStringLiteral("Фамилия");
  case column::age:
    return QStringLiteral("Възраст");
  case column::sex:
    return QStringLiteral("Пол");
  case column::phone:
    return QStringLiteral("Телефон");
  }
  return QVariant();
}

void PatientTableModel::setPatients(const QList<Patient> &patients_arg) {
  beginResetModel();
  patients = patients_arg;
  endResetModel();
}

const Patient &PatientTableModel::getPatient(int row) const {
  return patients.at(row);
}

} // namespace medoffice::gui
