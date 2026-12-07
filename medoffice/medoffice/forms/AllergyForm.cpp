#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/AllergyForm.h>
#include <QDialogButtonBox>
#include <QFormLayout>
namespace medoffice::gui {

AllergyForm::AllergyForm(const std::optional<Allergy> &allergy_arg,
                         QWidget *parent)
    : QDialog(parent), allergy(allergy_arg),
      allergen_edit(new QLineEdit(this)), reaction_edit(new QLineEdit(this)),
      severity_combo(new QComboBox(this)) {
  setWindowTitle(QStringLiteral("Алергия"));
  for (const Allergy::Severity severity :
       {Allergy::Severity::Mild, Allergy::Severity::Moderate,
        Allergy::Severity::Severe}) {
    severity_combo->addItem(severityText(severity),
                            static_cast<int>(severity));
  }
  Allergy::Severity severity = Allergy::Severity::Moderate;
  if (allergy) {
    allergen_edit->setText(allergy->getAllergen());
    reaction_edit->setText(allergy->getReaction());
    severity = allergy->getSeverity();
  }
  severity_combo->setCurrentIndex(
      severity_combo->findData(static_cast<int>(severity)));

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &AllergyForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &AllergyForm::reject);

  auto *layout = new QFormLayout(this);
  layout->addRow(QStringLiteral("Алерген:"), allergen_edit);
  layout->addRow(QStringLiteral("Реакция:"), reaction_edit);
  layout->addRow(QStringLiteral("Тежест:"), severity_combo);
  layout->addRow(buttons);
}

const Allergy &AllergyForm::getAllergy() const { return *allergy; }

void AllergyForm::accept() {
  try {
    allergy = Allergy(allergen_edit->text(), reaction_edit->text(),
                      static_cast<Allergy::Severity>(
                          severity_combo->currentData().toInt()));
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
