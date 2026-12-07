#include <medoffice/Colors.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/MedicationForm.h>
#include <medoffice/forms/PrescriptionDialog.h>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
namespace medoffice::gui {

PrescriptionDialog::PrescriptionDialog(
    const std::optional<Prescription> &prescription_arg,
    const Patient &patient_arg, QWidget *parent)
    : QDialog(parent), prescription(prescription_arg), medications(),
      single_radio(new QRadioButton(QStringLiteral("Еднократна"), this)),
      multiple_radio(new QRadioButton(QStringLiteral("Многократна"), this)),
      dispensings_spin(new QSpinBox(this)),
      medication_list(new QListWidget(this)) {
  setWindowTitle(QStringLiteral("Рецепта"));
  resize(560, 420);
  dispensings_spin->setRange(2, 9);
  dispensings_spin->setPrefix(QStringLiteral("отпускания: "));
  connect(multiple_radio, &QRadioButton::toggled, dispensings_spin,
          &QSpinBox::setEnabled);
  single_radio->setChecked(true);
  dispensings_spin->setEnabled(false);
  medication_list->setWordWrap(true);
  if (prescription) {
    medications = prescription->getMedications();
    if (prescription->getMode() == Prescription::DispensingMode::Multiple) {
      multiple_radio->setChecked(true);
      dispensings_spin->setValue(prescription->getDispensings());
    }
  }

  const QString allergies = allergiesText(patient_arg);
  auto *allergy_label = new QLabel(
      QStringLiteral("<b>Алергии: %1</b>").arg(allergies.toHtmlEscaped()),
      this);
  allergy_label->setStyleSheet(allergy_style);
  allergy_label->setWordWrap(true);
  allergy_label->setVisible(!allergies.isEmpty());

  auto *mode_row = new QHBoxLayout();
  mode_row->addWidget(single_radio);
  mode_row->addWidget(multiple_radio);
  mode_row->addWidget(dispensings_spin);
  mode_row->addStretch();

  auto *box = new QGroupBox(QStringLiteral("Лекарства"), this);
  auto *add_button = new QPushButton(QStringLiteral("Добави..."), box);
  auto *edit_button = new QPushButton(QStringLiteral("Промени..."), box);
  auto *remove_button = new QPushButton(QStringLiteral("Премахни"), box);
  connect(add_button, &QPushButton::clicked, this,
          &PrescriptionDialog::addMedication);
  connect(edit_button, &QPushButton::clicked, this,
          &PrescriptionDialog::editMedication);
  connect(remove_button, &QPushButton::clicked, this,
          &PrescriptionDialog::removeMedication);
  connect(medication_list, &QListWidget::itemDoubleClicked, this,
          &PrescriptionDialog::editMedication);
  auto *button_column = new QVBoxLayout();
  button_column->addWidget(add_button);
  button_column->addWidget(edit_button);
  button_column->addWidget(remove_button);
  button_column->addStretch();
  auto *box_layout = new QHBoxLayout(box);
  box_layout->addWidget(medication_list);
  box_layout->addLayout(button_column);

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this,
          &PrescriptionDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this,
          &PrescriptionDialog::reject);

  auto *layout = new QVBoxLayout(this);
  layout->addWidget(allergy_label);
  layout->addLayout(mode_row);
  layout->addWidget(box, 1);
  layout->addWidget(buttons);
  showMedications();
}

const Prescription &PrescriptionDialog::getPrescription() const {
  return *prescription;
}

void PrescriptionDialog::showMedications() {
  medication_list->clear();
  for (const Medication &medication : medications) {
    medication_list->addItem(
        QStringLiteral("%1, %2: %3")
            .arg(medication.getName(), medication.quantityText(),
                 medication.dosageText().replace(
                     QStringLiteral("\n"), QStringLiteral("; "))));
  }
}

void PrescriptionDialog::addMedication() {
  MedicationForm form(std::nullopt, this);
  if (form.exec() == QDialog::Accepted) {
    medications.append(form.getMedication());
    showMedications();
  }
}

void PrescriptionDialog::editMedication() {
  const int row = medication_list->currentRow();
  if (row < 0) {
    return;
  }
  MedicationForm form(medications.at(row), this);
  if (form.exec() == QDialog::Accepted) {
    medications[row] = form.getMedication();
    showMedications();
  }
}

void PrescriptionDialog::removeMedication() {
  const int row = medication_list->currentRow();
  if (row >= 0) {
    medications.removeAt(row);
    showMedications();
  }
}

void PrescriptionDialog::accept() {
  try {
    if (multiple_radio->isChecked()) {
      prescription = Prescription(Prescription::DispensingMode::Multiple,
                                  dispensings_spin->value(), medications);
    } else {
      prescription = Prescription(medications);
    }
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
