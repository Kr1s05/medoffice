#include <medoffice/ErrorBox.h>
#include <medoffice/forms/ConditionForm.h>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
namespace medoffice::gui {

ConditionForm::ConditionForm(const std::optional<Condition> &condition_arg,
                             QWidget *parent)
    : QDialog(parent), condition(condition_arg),
      description_edit(new QLineEdit(this)), start_edit(new QDateEdit(this)),
      unknown_check(new QCheckBox(QStringLiteral("Неизвестна"), this)) {
  setWindowTitle(QStringLiteral("Заболяване"));
  start_edit->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
  start_edit->setCalendarPopup(true);
  start_edit->setDate(QDate::currentDate());
  connect(unknown_check, &QCheckBox::toggled, start_edit,
          &QDateEdit::setDisabled);
  if (condition) {
    description_edit->setText(condition->getDescription());
    if (condition->getStartDate().isValid()) {
      start_edit->setDate(condition->getStartDate());
    } else {
      unknown_check->setChecked(true);
    }
  }

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &ConditionForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &ConditionForm::reject);

  auto *date_row = new QHBoxLayout();
  date_row->addWidget(start_edit);
  date_row->addWidget(unknown_check);
  auto *layout = new QFormLayout(this);
  layout->addRow(QStringLiteral("Описание:"), description_edit);
  layout->addRow(QStringLiteral("От:"), date_row);
  layout->addRow(buttons);
}

const Condition &ConditionForm::getCondition() const { return *condition; }

void ConditionForm::accept() {
  try {
    condition = Condition(description_edit->text(),
                          unknown_check->isChecked() ? QDate()
                                                     : start_edit->date());
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
