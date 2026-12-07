#include <medoffice/models/DoctorTableModel.h>
namespace medoffice::gui {
namespace {

namespace column {
enum : int { uin, first_name, last_name, specialty, duration, phone, count };
} // namespace column

} // namespace

DoctorTableModel::DoctorTableModel(QObject *parent)
    : QAbstractTableModel(parent), doctors() {}

int DoctorTableModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : doctors.size();
}

int DoctorTableModel::columnCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : column::count;
}

QVariant DoctorTableModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || role != Qt::DisplayRole) {
    return QVariant();
  }
  const Doctor &doctor = doctors.at(index.row());
  switch (index.column()) {
  case column::uin:
    return doctor.getUin();
  case column::first_name:
    return doctor.getFirstName();
  case column::last_name:
    return doctor.getLastName();
  case column::specialty:
    return doctor.getSpecialty().getName();
  case column::duration:
    return doctor.getDefaultAppointmentDuration();
  case column::phone:
    return doctor.getPhone();
  }
  return QVariant();
}

QVariant DoctorTableModel::headerData(int section, Qt::Orientation orientation,
                                      int role) const {
  if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
    return QVariant();
  }
  switch (section) {
  case column::uin:
    return QStringLiteral("УИН");
  case column::first_name:
    return QStringLiteral("Име");
  case column::last_name:
    return QStringLiteral("Фамилия");
  case column::specialty:
    return QStringLiteral("Специалност");
  case column::duration:
    return QStringLiteral("Час (мин)");
  case column::phone:
    return QStringLiteral("Телефон");
  }
  return QVariant();
}

void DoctorTableModel::setDoctors(const QList<Doctor> &doctors_arg) {
  beginResetModel();
  doctors = doctors_arg;
  endResetModel();
}

const Doctor &DoctorTableModel::getDoctor(int row) const {
  return doctors.at(row);
}

} // namespace medoffice::gui
