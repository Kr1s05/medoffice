#ifndef MEDOFFICE_PATIENT_TABLE_MODEL_H
#define MEDOFFICE_PATIENT_TABLE_MODEL_H
#include <libmedoffice/domain/patient/Patient.h>
#include <QAbstractTableModel>
#include <QList>
namespace medoffice::gui {
// read-only, no setData() or editable flags
class PatientTableModel : public QAbstractTableModel {
  Q_OBJECT

public:
  explicit PatientTableModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index,
                int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation,
                      int role = Qt::DisplayRole) const override;

  void setPatients(const QList<Patient> &patients_arg);
  const Patient &getPatient(int row) const;

private:
  QList<Patient> patients;
};
} // namespace medoffice::gui
#endif
