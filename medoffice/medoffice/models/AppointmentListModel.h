#ifndef MEDOFFICE_APPOINTMENT_LIST_MODEL_H
#define MEDOFFICE_APPOINTMENT_LIST_MODEL_H
#include <libmedoffice/domain/Appointment.h>
#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
namespace medoffice::gui {
// a patient's upcoming appointments, yellow = outside working hours
class AppointmentListModel : public QAbstractTableModel {
  Q_OBJECT

public:
  explicit AppointmentListModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index,
                int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation,
                      int role = Qt::DisplayRole) const override;

  void setAppointments(const QList<Appointment> &appointments_arg,
                       const QHash<qint64, QString> &doctor_names_arg,
                       const QSet<qint64> &outside_ids_arg);
  const Appointment &getAppointment(int row) const;

private:
  QList<Appointment> appointments;
  QHash<qint64, QString> doctor_names;
  QSet<qint64> outside_ids;
};
} // namespace medoffice::gui
#endif
