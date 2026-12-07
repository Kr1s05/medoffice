#ifndef MEDOFFICE_INTERVAL_FORM_H
#define MEDOFFICE_INTERVAL_FORM_H
#include <libmedoffice/domain/doctor/WorkingHours.h>
#include <QComboBox>
#include <QDialog>
#include <QTimeEdit>
namespace medoffice::gui {
class IntervalForm : public QDialog {
  Q_OBJECT

public:
  IntervalForm(const WorkingHours &hours_arg, QWidget *parent);
  IntervalForm(const WorkingHours &hours_arg, Qt::DayOfWeek day_arg,
               qsizetype index_arg, QWidget *parent);

  const WorkingHours &getWorkingHours() const;

public slots:
  void accept() override;

private:
  WorkingHours hours;
  // -1 means new
  qsizetype index;
  QComboBox *day_combo;
  QTimeEdit *start_edit;
  QTimeEdit *end_edit;
};
} // namespace medoffice::gui
#endif
