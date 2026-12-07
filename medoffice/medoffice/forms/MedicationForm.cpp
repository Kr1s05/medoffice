#include <medoffice/ErrorBox.h>
#include <medoffice/forms/MedicationForm.h>
#include <QDialogButtonBox>
#include <QFormLayout>
namespace medoffice::gui {

MedicationForm::MedicationForm(const std::optional<Medication> &medication_arg,
                               QWidget *parent)
    : QDialog(parent), medication(medication_arg),
      name_edit(new QLineEdit(this)), quantity_spin(new QSpinBox(this)),
      dose_edit(new QLineEdit(this)), frequency_edit(new QLineEdit(this)),
      duration_edit(new QLineEdit(this)), note_edit(new QLineEdit(this)) {
  setWindowTitle(QStringLiteral("Лекарство"));
  resize(480, 260);
  name_edit->setPlaceholderText(
      QStringLiteral("с количеството вещество, напр. Парацетамол 500 mg"));
  quantity_spin->setRange(1, 99);
  quantity_spin->setSuffix(QStringLiteral(" опак."));
  dose_edit->setPlaceholderText(QStringLiteral("напр. 1 таблетка"));
  frequency_edit->setPlaceholderText(QStringLiteral("напр. 3 пъти дневно"));
  duration_edit->setPlaceholderText(QStringLiteral("напр. 5 дни"));
  note_edit->setPlaceholderText(QStringLiteral("напр. след храна"));

  if (medication) {
    name_edit->setText(medication->getName());
    quantity_spin->setValue(medication->getQuantity());
    dose_edit->setText(medication->getDose());
    frequency_edit->setText(medication->getFrequency());
    duration_edit->setText(medication->getDuration());
    note_edit->setText(medication->getNote());
  }

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &MedicationForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &MedicationForm::reject);

  auto *layout = new QFormLayout(this);
  layout->addRow(QStringLiteral("Лекарство:"), name_edit);
  layout->addRow(QStringLiteral("Количество:"), quantity_spin);
  layout->addRow(QStringLiteral("Доза:"), dose_edit);
  layout->addRow(QStringLiteral("Честота:"), frequency_edit);
  layout->addRow(QStringLiteral("Продължителност:"), duration_edit);
  layout->addRow(QStringLiteral("Бележка:"), note_edit);
  layout->addRow(buttons);
}

const Medication &MedicationForm::getMedication() const {
  return *medication;
}

void MedicationForm::accept() {
  try {
    medication = Medication(name_edit->text(), quantity_spin->value(),
                            dose_edit->text(), frequency_edit->text(),
                            duration_edit->text(), note_edit->text());
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
