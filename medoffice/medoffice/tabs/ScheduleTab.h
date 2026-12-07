#ifndef MEDOFFICE_SCHEDULE_TAB_H
#define MEDOFFICE_SCHEDULE_TAB_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <medoffice/AppContext.h>
#include <medoffice/models/AgendaModel.h>
#include <QCalendarWidget>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTableView>
#include <QWidget>
#include <optional>
namespace medoffice::gui {
// calendar view with the doctor's day
class ScheduleTab : public QWidget {
  Q_OBJECT

public:
  explicit ScheduleTab(AppContext &context_arg, QWidget *parent = nullptr);

public slots:
  void reload();

private:
  AppContext &context;
  QComboBox *doctor_combo;
  QCalendarWidget *calendar;
  QLabel *title_label;
  AgendaModel *model;
  QTableView *table;
  QPushButton *book_button;
  QPushButton *cancel_button;
  QPushButton *move_button;
  QPushButton *examine_button;
  std::optional<Doctor> doctor;

  void loadAgenda();
  int selectedRow() const;
  // nullptr if the row isn't an appointment
  const Appointment *selectedAppointment() const;
  void updateButtons();
  void book();
  void cancelSelected();
  void moveSelected();
  void examineSelected();
};
} // namespace medoffice::gui
#endif
