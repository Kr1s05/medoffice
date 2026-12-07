#include <libmedoffice/domain/patient/Egn.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/AllergyForm.h>
#include <medoffice/forms/ConditionForm.h>
#include <medoffice/forms/PatientForm.h>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
namespace medoffice::gui {
namespace {

bool confirmRemove(QWidget *parent, const QString &text) {
  return QMessageBox::question(parent, QStringLiteral("Премахване"), text) ==
         QMessageBox::Yes;
}

} // namespace

PatientForm::PatientForm(AppContext &context_arg,
                         const std::optional<Patient> &patient_arg,
                         QWidget *parent)
    : QDialog(parent), context(context_arg), patient(patient_arg),
      first_name_edit(new QLineEdit(this)),
      middle_name_edit(new QLineEdit(this)),
      last_name_edit(new QLineEdit(this)), egn_edit(new QLineEdit(this)),
      egn_warning(new QLabel(
          QStringLiteral("Промяната на ЕГН променя датата на раждане и пола."),
          this)),
      birth_label(new QLabel(this)), phone_edit(new QLineEdit(this)),
      address_edit(new QLineEdit(this)), allergy_box(nullptr),
      allergy_list(new QListWidget(this)), condition_box(nullptr),
      condition_list(new QListWidget(this)) {
  setWindowTitle(QStringLiteral("Пациент"));
  resize(520, 640);
  egn_warning->setStyleSheet(QStringLiteral("color: gray"));
  allergy_box = createListBox(QStringLiteral("Алергии"), allergy_list,
                              &PatientForm::addAllergy,
                              &PatientForm::editAllergy,
                              &PatientForm::removeAllergy);
  condition_box = createListBox(QStringLiteral("Заболявания"), condition_list,
                                &PatientForm::addCondition,
                                &PatientForm::editCondition,
                                &PatientForm::removeCondition);
  if (patient) {
    first_name_edit->setText(patient->getFirstName());
    middle_name_edit->setText(patient->getMiddleName());
    last_name_edit->setText(patient->getLastName());
    egn_edit->setText(patient->identifier());
    phone_edit->setText(patient->getPhone());
    address_edit->setText(patient->getAddress());
  }

  auto *buttons = new QDialogButtonBox(this);
  QPushButton *save_button =
      buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::ApplyRole);
  buttons->addButton(QStringLiteral("Затвори"), QDialogButtonBox::RejectRole);
  connect(save_button, &QPushButton::clicked, this, &PatientForm::save);
  connect(buttons, &QDialogButtonBox::rejected, this, &PatientForm::reject);

  auto *fields = new QFormLayout();
  fields->addRow(QStringLiteral("Име:"), first_name_edit);
  fields->addRow(QStringLiteral("Презиме:"), middle_name_edit);
  fields->addRow(QStringLiteral("Фамилия:"), last_name_edit);
  fields->addRow(QStringLiteral("ЕГН:"), egn_edit);
  fields->addRow(QString(), egn_warning);
  fields->addRow(QStringLiteral("Роден / пол:"), birth_label);
  fields->addRow(QStringLiteral("Телефон:"), phone_edit);
  fields->addRow(QStringLiteral("Адрес:"), address_edit);
  auto *layout = new QVBoxLayout(this);
  layout->addLayout(fields);
  layout->addWidget(allergy_box);
  layout->addWidget(condition_box);
  layout->addWidget(buttons);
  showSaved();
}

QGroupBox *PatientForm::createListBox(const QString &title, QListWidget *list,
                                      void (PatientForm::*add)(),
                                      void (PatientForm::*edit)(),
                                      void (PatientForm::*remove)()) {
  auto *box = new QGroupBox(title, this);
  auto *add_button = new QPushButton(QStringLiteral("Добави..."), box);
  auto *edit_button = new QPushButton(QStringLiteral("Промени..."), box);
  auto *remove_button = new QPushButton(QStringLiteral("Премахни"), box);
  connect(add_button, &QPushButton::clicked, this, add);
  connect(edit_button, &QPushButton::clicked, this, edit);
  connect(remove_button, &QPushButton::clicked, this, remove);
  connect(list, &QListWidget::itemDoubleClicked, this, edit);

  auto *button_column = new QVBoxLayout();
  button_column->addWidget(add_button);
  button_column->addWidget(edit_button);
  button_column->addWidget(remove_button);
  button_column->addStretch();
  auto *layout = new QHBoxLayout(box);
  layout->addWidget(list);
  layout->addLayout(button_column);
  return box;
}

void PatientForm::showSaved() {
  egn_warning->setVisible(patient.has_value());
  allergy_box->setEnabled(patient.has_value());
  condition_box->setEnabled(patient.has_value());
  allergy_list->clear();
  condition_list->clear();
  if (!patient) {
    birth_label->setText(QStringLiteral("от ЕГН, след запис"));
    return;
  }
  birth_label->setText(QStringLiteral("%1, %2").arg(
      dateText(patient->getBirthDate()), sexText(patient->getSex())));
  for (const Allergy &allergy : patient->getAllergies()) {
    QString text = allergyText(allergy);
    if (!allergy.getReaction().isEmpty()) {
      text += QStringLiteral(" – ") + allergy.getReaction();
    }
    allergy_list->addItem(text);
  }
  for (const Condition &condition : patient->getConditions()) {
    condition_list->addItem(conditionText(condition));
  }
}

void PatientForm::save() {
  try {
    const Egn egn(egn_edit->text());
    if (!patient) {
      const qint64 id = context.getPatientRepository().insert(
          Patient(first_name_edit->text(), middle_name_edit->text(),
                  last_name_edit->text(), phone_edit->text(),
                  address_edit->text(), egn));
      patient = context.getPatientRepository().find(id);
    } else {
      Patient changed = *patient;
      changed.setFirstName(first_name_edit->text());
      changed.setMiddleName(middle_name_edit->text());
      changed.setLastName(last_name_edit->text());
      changed.setPhone(phone_edit->text());
      changed.setAddress(address_edit->text());
      changed.setEgn(egn);
      context.getPatientRepository().update(changed);
      patient = changed;
    }
    showSaved();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void PatientForm::store(const Patient &changed) {
  try {
    context.getPatientRepository().update(changed);
    patient = changed;
    showSaved();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void PatientForm::addAllergy() {
  AllergyForm form(std::nullopt, this);
  if (form.exec() == QDialog::Accepted) {
    Patient changed = *patient;
    changed.addAllergy(form.getAllergy());
    store(changed);
  }
}

void PatientForm::editAllergy() {
  const int row = allergy_list->currentRow();
  if (row < 0) {
    return;
  }
  AllergyForm form(patient->getAllergies().at(row), this);
  if (form.exec() == QDialog::Accepted) {
    Patient changed = *patient;
    changed.updateAllergy(row, form.getAllergy());
    store(changed);
  }
}

void PatientForm::removeAllergy() {
  const int row = allergy_list->currentRow();
  if (row < 0 ||
      !confirmRemove(this,
                     QStringLiteral("Да се премахне ли алергията „%1“?")
                         .arg(patient->getAllergies().at(row).getAllergen()))) {
    return;
  }
  Patient changed = *patient;
  changed.removeAllergy(row);
  store(changed);
}

void PatientForm::addCondition() {
  ConditionForm form(std::nullopt, this);
  if (form.exec() == QDialog::Accepted) {
    Patient changed = *patient;
    changed.addCondition(form.getCondition());
    store(changed);
  }
}

void PatientForm::editCondition() {
  const int row = condition_list->currentRow();
  if (row < 0) {
    return;
  }
  ConditionForm form(patient->getConditions().at(row), this);
  if (form.exec() == QDialog::Accepted) {
    Patient changed = *patient;
    changed.updateCondition(row, form.getCondition());
    store(changed);
  }
}

void PatientForm::removeCondition() {
  const int row = condition_list->currentRow();
  if (row < 0 ||
      !confirmRemove(
          this, QStringLiteral("Да се премахне ли заболяването „%1“?")
                    .arg(patient->getConditions().at(row).getDescription()))) {
    return;
  }
  Patient changed = *patient;
  changed.removeCondition(row);
  store(changed);
}

} // namespace medoffice::gui
