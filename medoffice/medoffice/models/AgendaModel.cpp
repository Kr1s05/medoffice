#include <medoffice/Colors.h>
#include <medoffice/Texts.h>
#include <medoffice/models/AgendaModel.h>
#include <QBrush>
#include <QFont>
#include <algorithm>
namespace medoffice::gui {
namespace {

namespace column {
enum : int { start, end, status, patient, egn, count };
} // namespace column

} // namespace

AgendaModel::AgendaModel(QObject *parent)
    : QAbstractTableModel(parent), rows() {}

int AgendaModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : rows.size();
}

int AgendaModel::columnCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : column::count;
}

QVariant AgendaModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid()) {
    return QVariant();
  }
  const Row &row = rows.at(index.row());
  if (role == Qt::BackgroundRole && row.outside) {
    return QBrush(outside_hours_color);
  }
  if (role == Qt::ForegroundRole && row.kind == Kind::Appointment &&
      !row.appointment->isActive()) {
    return QBrush(Qt::gray);
  }
  if (role == Qt::FontRole && row.kind != Kind::Appointment) {
    QFont font;
    font.setItalic(true);
    return font;
  }
  if (role != Qt::DisplayRole) {
    return QVariant();
  }
  if (row.kind == Kind::DayOff) {
    return index.column() == column::status ? QStringLiteral("Неработен ден")
                                            : QVariant();
  }
  switch (index.column()) {
  case column::start:
    return timeText(row.start);
  case column::end:
    return timeText(row.end);
  case column::status:
    if (row.kind == Kind::Gap) {
      return QStringLiteral("свободно");
    }
    if (!row.appointment->isActive()) {
      return QStringLiteral("отменен");
    }
    return row.outside ? QStringLiteral("извън работното време")
                       : QStringLiteral("час");
  case column::patient:
    return row.patient_name;
  case column::egn:
    return row.egn;
  }
  return QVariant();
}

QVariant AgendaModel::headerData(int section, Qt::Orientation orientation,
                                 int role) const {
  if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
    return QVariant();
  }
  switch (section) {
  case column::start:
    return QStringLiteral("Начало");
  case column::end:
    return QStringLiteral("Край");
  case column::status:
    return QStringLiteral("Статус");
  case column::patient:
    return QStringLiteral("Пациент");
  case column::egn:
    return QStringLiteral("ЕГН");
  }
  return QVariant();
}

void AgendaModel::setDay(bool day_off, const QList<Appointment> &appointments,
                         const QList<TimeInterval> &gaps,
                         const QSet<qint64> &outside_ids,
                         const QHash<qint64, Patient> &patients) {
  beginResetModel();
  rows.clear();
  for (const Appointment &appointment : appointments) {
    const auto patient = patients.constFind(appointment.getPatientId());
    const bool known = patient != patients.constEnd();
    rows.append({Kind::Appointment, appointment.getStart().time(),
                 appointment.getEnd().time(), appointment,
                 known ? patient->getFullName() : QString(),
                 known ? patient->identifier() : QString(),
                 outside_ids.contains(appointment.getId())});
  }
  for (const TimeInterval &gap : gaps) {
    rows.append({Kind::Gap, gap.getStart(), gap.getEnd(), std::nullopt,
                 QString(), QString(), false});
  }
  std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
    return a.start < b.start;
  });
  if (day_off) {
    rows.prepend({Kind::DayOff, QTime(), QTime(), std::nullopt, QString(),
                  QString(), false});
  }
  endResetModel();
}

void AgendaModel::clear() {
  beginResetModel();
  rows.clear();
  endResetModel();
}

const Appointment *AgendaModel::getAppointment(int row) const {
  const Row &agenda_row = rows.at(row);
  return agenda_row.appointment ? &agenda_row.appointment.value() : nullptr;
}

std::optional<TimeInterval> AgendaModel::getGap(int row) const {
  const Row &agenda_row = rows.at(row);
  if (agenda_row.kind != Kind::Gap) {
    return std::nullopt;
  }
  return TimeInterval(agenda_row.start, agenda_row.end);
}

} // namespace medoffice::gui
