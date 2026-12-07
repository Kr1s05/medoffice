#ifndef MEDOFFICE_EXAMINATION_TABLE_MODEL_H
#define MEDOFFICE_EXAMINATION_TABLE_MODEL_H
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QString>
namespace medoffice::gui {
// cancelled sheets are greyed out
class ExaminationTableModel : public QAbstractTableModel {
  Q_OBJECT

public:
  // role with the raw value, used for sorting
  static constexpr int sort_role = Qt::UserRole;

  explicit ExaminationTableModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index,
                int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation,
                      int role = Qt::DisplayRole) const override;

  // names are looked up by patient and doctor id
  void setExaminations(const QList<MedicalExamination> &examinations_arg,
                       const QHash<qint64, QString> &patient_names_arg,
                       const QHash<qint64, QString> &doctor_names_arg);
  const MedicalExamination &getExamination(int row) const;
  QString getPatientName(int row) const;
  QString getDoctorName(int row) const;

private:
  QList<MedicalExamination> examinations;
  QHash<qint64, QString> patient_names;
  QHash<qint64, QString> doctor_names;
};
} // namespace medoffice::gui
#endif
