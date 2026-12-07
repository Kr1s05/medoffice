#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/IntervalForm.h>
#include <QDialogButtonBox>
#include <QFormLayout>
namespace medoffice::gui {

IntervalForm::IntervalForm(const WorkingHours &hours_arg, QWidget *parent)
    : QDialog(parent), hours(hours_arg), index(-1),
      day_combo(new QComboBox(this)), start_edit(new QTimeEdit(this)),
      end_edit(new QTimeEdit(this)) {
  setWindowTitle(QStringLiteral("Работен интервал"));
  for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
    day_combo->addItem(dayText(static_cast<Qt::DayOfWeek>(day)), day);
  }
  start_edit->setDisplayFormat(QStringLiteral("HH:mm"));
  end_edit->setDisplayFormat(QStringLiteral("HH:mm"));
  start_edit->setTime(QTime(8, 0));
  end_edit->setTime(QTime(12, 0));

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &IntervalForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &IntervalForm::reject);

  auto *layout = new QFormLayout(this);
  layout->addRow(QStringLiteral("Ден:"), day_combo);
  layout->addRow(QStringLiteral("От:"), start_edit);
  layout->addRow(QStringLiteral("До:"), end_edit);
  layout->addRow(buttons);
}

IntervalForm::IntervalForm(const WorkingHours &hours_arg,
                           Qt::DayOfWeek day_arg, qsizetype index_arg,
                           QWidget *parent)
    : IntervalForm(hours_arg, parent) {
  index = index_arg;
  const TimeInterval &interval = hours.viewHoursOnDay(day_arg).at(index);
  day_combo->setCurrentIndex(day_combo->findData(static_cast<int>(day_arg)));
  day_combo->setEnabled(false);
  start_edit->setTime(interval.getStart());
  end_edit->setTime(interval.getEnd());
}

const WorkingHours &IntervalForm::getWorkingHours() const { return hours; }

void IntervalForm::accept() {
  try {
    const auto day =
        static_cast<Qt::DayOfWeek>(day_combo->currentData().toInt());
    const TimeInterval interval(start_edit->time(), end_edit->time());
    WorkingHours changed = hours;
    if (index < 0) {
      changed.addInterval(day, interval);
    } else {
      changed.updateInterval(day, index, interval);
    }
    hours = changed;
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
