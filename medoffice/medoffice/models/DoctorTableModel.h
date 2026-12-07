#ifndef MEDOFFICE_DOCTOR_TABLE_MODEL_H
#define MEDOFFICE_DOCTOR_TABLE_MODEL_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <QAbstractTableModel>
#include <QList>
namespace medoffice::gui {
class DoctorTableModel : public QAbstractTableModel {
  Q_OBJECT

public:
  explicit DoctorTableModel(QObject *parent);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index,
                int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation,
                      int role = Qt::DisplayRole) const override;

  void setDoctors(const QList<Doctor> &doctors_arg);
  const Doctor &getDoctor(int row) const;

private:
  QList<Doctor> doctors;
};
} // namespace medoffice::gui
#endif
