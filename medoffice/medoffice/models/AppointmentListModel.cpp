#include <medoffice/Colors.h>
#include <medoffice/Texts.h>
#include <medoffice/models/AppointmentListModel.h>
#include <QBrush>
namespace medoffice::gui {
namespace {

namespace column {
enum : int { time, doctor, count };
} // namespace column

} // namespace

AppointmentListModel::AppointmentListModel(QObject *parent)
    : QAbstractTableModel(parent), appointments(), doctor_names(),
      outside_ids() {}

int AppointmentListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : appointments.size();
}

int AppointmentListModel::columnCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : column::count;
}

QVariant AppointmentListModel::data(const QModelIndex &index,
                                    int role) const {
  if (!index.isValid()) {
    return QVariant();
  }
  const Appointment &appointment = appointments.at(index.row());
  if (role == Qt::BackgroundRole &&
      outside_ids.contains(appointment.getId())) {
    return QBrush(outside_hours_color);
  }
  if (role != Qt::DisplayRole) {
    return QVariant();
  }
  switch (index.column()) {
  case column::time:
    return dateText(appointment.getStart().date()) + QStringLiteral(" ") +
           intervalText(appointment.getInterval());
  case column::doctor:
    return doctor_names.value(appointment.getDoctorId());
  }
  return QVariant();
}

QVariant AppointmentListModel::headerData(int section,
                                          Qt::Orientation orientation,
                                          int role) const {
  if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
    return QVariant();
  }
  switch (section) {
  case column::time:
    return QStringLiteral("Дата и час");
  case column::doctor:
    return QStringLiteral("Лекар");
  }
  return QVariant();
}

void AppointmentListModel::setAppointments(
    const QList<Appointment> &appointments_arg,
    const QHash<qint64, QString> &doctor_names_arg,
    const QSet<qint64> &outside_ids_arg) {
  beginResetModel();
  appointments = appointments_arg;
  doctor_names = doctor_names_arg;
  outside_ids = outside_ids_arg;
  endResetModel();
}

const Appointment &AppointmentListModel::getAppointment(int row) const {
  return appointments.at(row);
}

} // namespace medoffice::gui
