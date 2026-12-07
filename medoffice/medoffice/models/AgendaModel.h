#ifndef MEDOFFICE_AGENDA_MODEL_H
#define MEDOFFICE_AGENDA_MODEL_H
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/doctor/TimeInterval.h>
#include <libmedoffice/domain/patient/Patient.h>
#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QSet>
#include <optional>
namespace medoffice::gui {
class AgendaModel : public QAbstractTableModel {
  Q_OBJECT

public:
  explicit AgendaModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index,
                int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation,
                      int role = Qt::DisplayRole) const override;

  void setDay(bool day_off, const QList<Appointment> &appointments,
              const QList<TimeInterval> &gaps, const QSet<qint64> &outside_ids,
              const QHash<qint64, Patient> &patients);
  void clear();
  // nullptr if not an appointment, gone after the next reset
  const Appointment *getAppointment(int row) const;
  std::optional<TimeInterval> getGap(int row) const;

private:
  enum class Kind { DayOff, Appointment, Gap };
  class Row {
  public:
    Kind kind;
    QTime start, end;
    std::optional<Appointment> appointment;
    QString patient_name, egn;
    bool outside;
  };
  QList<Row> rows;
};
} // namespace medoffice::gui
#endif
