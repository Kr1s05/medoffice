#include <medoffice/Texts.h>
#include <medoffice/models/ExaminationTableModel.h>
#include <QBrush>
namespace medoffice::gui {
namespace {

namespace column {
enum : int { number, examined_at, patient, doctor, diagnosis, status, count };
} // namespace column

} // namespace

ExaminationTableModel::ExaminationTableModel(QObject *parent)
    : QAbstractTableModel(parent), examinations(), patient_names(),
      doctor_names() {}

int ExaminationTableModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : examinations.size();
}

int ExaminationTableModel::columnCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : column::count;
}

QVariant ExaminationTableModel::data(const QModelIndex &index,
                                     int role) const {
  if (!index.isValid()) {
    return QVariant();
  }
  const MedicalExamination &examination = examinations.at(index.row());
  if (role == Qt::ForegroundRole && !examination.isIssued()) {
    return QBrush(Qt::gray);
  }
  if (role == sort_role && index.column() == column::number) {
    return examination.getNumber();
  }
  if (role == sort_role && index.column() == column::examined_at) {
    return examination.getExaminedAt();
  }
  if (role != Qt::DisplayRole && role != sort_role) {
    return QVariant();
  }
  switch (index.column()) {
  case column::number:
    return QString::number(examination.getNumber());
  case column::examined_at:
    return dateTimeText(examination.getExaminedAt());
  case column::patient:
    return getPatientName(index.row());
  case column::doctor:
    return getDoctorName(index.row());
  case column::diagnosis:
    return examination.getDiagnosis().getCode() + QStringLiteral(" ") +
           examination.getDiagnosis().getName();
  case column::status:
    return examination.isIssued() ? QStringLiteral("издаден")
                                  : QStringLiteral("анулиран");
  }
  return QVariant();
}

QVariant ExaminationTableModel::headerData(int section,
                                           Qt::Orientation orientation,
                                           int role) const {
  if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
    return QVariant();
  }
  switch (section) {
  case column::number:
    return QStringLiteral("№");
  case column::examined_at:
    return QStringLiteral("Дата и час");
  case column::patient:
    return QStringLiteral("Пациент");
  case column::doctor:
    return QStringLiteral("Лекар");
  case column::diagnosis:
    return QStringLiteral("Основна диагноза");
  case column::status:
    return QStringLiteral("Статус");
  }
  return QVariant();
}

void ExaminationTableModel::setExaminations(
    const QList<MedicalExamination> &examinations_arg,
    const QHash<qint64, QString> &patient_names_arg,
    const QHash<qint64, QString> &doctor_names_arg) {
  beginResetModel();
  examinations = examinations_arg;
  patient_names = patient_names_arg;
  doctor_names = doctor_names_arg;
  endResetModel();
}

const MedicalExamination &ExaminationTableModel::getExamination(
    int row) const {
  return examinations.at(row);
}

QString ExaminationTableModel::getPatientName(int row) const {
  return patient_names.value(examinations.at(row).getPatientId());
}

QString ExaminationTableModel::getDoctorName(int row) const {
  return doctor_names.value(examinations.at(row).getDoctorId());
}

} // namespace medoffice::gui
