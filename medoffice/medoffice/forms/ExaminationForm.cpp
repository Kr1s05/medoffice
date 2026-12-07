#include <libmedoffice/domain/examination/Diagnosis.h>
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <medoffice/Colors.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/ExaminationForm.h>
#include <medoffice/forms/PrescriptionDialog.h>
#include <medoffice/widgets/DoctorCombo.h>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
namespace medoffice::gui {
namespace {

constexpr int code_limit = 50;
// the field gets the bare code, the popup shows code + name
constexpr int code_role = Qt::UserRole;

} // namespace

ExaminationForm::ExaminationForm(AppContext &context_arg,
                                 const Patient &patient_arg,
                                 const Doctor &doctor_arg,
                                 const Appointment &appointment_arg,
                                 QWidget *parent)
    : QDialog(parent), context(context_arg), patient(patient_arg),
      day_appointments(), appointment_combo(new QComboBox(this)),
      doctor_combo(new QComboBox(this)),
      examined_edit(new QDateTimeEdit(QDateTime::currentDateTime(), this)),
      symptoms_edit(new QPlainTextEdit(this)),
      anamnesis_edit(new QPlainTextEdit(this)),
      objective_edit(new QPlainTextEdit(this)),
      treatment_edit(new QPlainTextEdit(this)),
      code_edit(new QLineEdit(this)), diagnosis_label(new QLabel(this)),
      code_model(new QStandardItemModel(this)),
      completer(new QCompleter(code_model, this)), prescription(),
      prescription_label(new QLabel(this)) {
  setUp();
  appointment_combo->addItem(appointment_arg.describe(),
                             appointment_arg.getId());
  appointment_combo->setEnabled(false);
  doctor_combo->addItem(doctorText(doctor_arg), doctor_arg.getId());
  doctor_combo->setEnabled(false);
}

ExaminationForm::ExaminationForm(AppContext &context_arg,
                                 const Patient &patient_arg, QWidget *parent)
    : QDialog(parent), context(context_arg), patient(patient_arg),
      day_appointments(), appointment_combo(new QComboBox(this)),
      doctor_combo(new QComboBox(this)),
      examined_edit(new QDateTimeEdit(QDateTime::currentDateTime(), this)),
      symptoms_edit(new QPlainTextEdit(this)),
      anamnesis_edit(new QPlainTextEdit(this)),
      objective_edit(new QPlainTextEdit(this)),
      treatment_edit(new QPlainTextEdit(this)),
      code_edit(new QLineEdit(this)), diagnosis_label(new QLabel(this)),
      code_model(new QStandardItemModel(this)),
      completer(new QCompleter(code_model, this)), prescription(),
      prescription_label(new QLabel(this)) {
  setUp();
  try {
    fillDoctorCombo(doctor_combo,
                    context.getDoctorRepository().search(QString()));
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  connect(appointment_combo, &QComboBox::currentIndexChanged, this,
          &ExaminationForm::appointmentChosen);
  // reload the appointments when the date changes
  connect(examined_edit, &QDateTimeEdit::dateChanged, this,
          &ExaminationForm::loadAppointments);
  loadAppointments();
}

void ExaminationForm::setUp() {
  setWindowTitle(QStringLiteral("Амбулаторен лист"));
  resize(760, 720);
  examined_edit->setDisplayFormat(QStringLiteral("dd.MM.yyyy HH:mm"));
  examined_edit->setCalendarPopup(true);
  diagnosis_label->setStyleSheet(QStringLiteral("color: gray"));
  completer->setCompletionRole(code_role);
  completer->setCompletionMode(QCompleter::UnfilteredPopupCompletion);
  code_edit->setCompleter(completer);
  code_edit->setPlaceholderText(QStringLiteral("код или част от името"));
  connect(code_edit, &QLineEdit::textEdited, this,
          &ExaminationForm::searchCodes);
  connect(code_edit, &QLineEdit::textChanged, this,
          &ExaminationForm::showDiagnosisName);

  const QString allergies = allergiesText(patient);
  auto *allergy_label = new QLabel(
      QStringLiteral("<b>Алергии: %1</b>").arg(allergies.toHtmlEscaped()),
      this);
  allergy_label->setStyleSheet(allergy_style);
  allergy_label->setWordWrap(true);
  allergy_label->setVisible(!allergies.isEmpty());

  auto *header = new QFormLayout();
  header->addRow(QStringLiteral("Пациент:"),
                 new QLabel(patientText(patient), this));
  header->addRow(QStringLiteral("Час:"), appointment_combo);
  header->addRow(QStringLiteral("Лекар:"), doctor_combo);
  header->addRow(QStringLiteral("Дата и час на прегледа:"), examined_edit);

  auto *texts = new QGridLayout();
  texts->addWidget(new QLabel(QStringLiteral("Симптоми:"), this), 0, 0);
  texts->addWidget(new QLabel(QStringLiteral("Анамнеза:"), this), 0, 1);
  texts->addWidget(symptoms_edit, 1, 0);
  texts->addWidget(anamnesis_edit, 1, 1);
  texts->addWidget(new QLabel(QStringLiteral("Обективно състояние:"), this),
                   2, 0);
  texts->addWidget(new QLabel(QStringLiteral("Лечение:"), this), 2, 1);
  texts->addWidget(objective_edit, 3, 0);
  texts->addWidget(treatment_edit, 3, 1);

  auto *diagnosis = new QHBoxLayout();
  diagnosis->addWidget(new QLabel(QStringLiteral("Основна диагноза (МКБ-10):"),
                                  this));
  diagnosis->addWidget(code_edit);
  diagnosis->addWidget(diagnosis_label, 1);

  auto *prescription_button =
      new QPushButton(QStringLiteral("Рецепта..."), this);
  auto *remove_button =
      new QPushButton(QStringLiteral("Премахни рецептата"), this);
  connect(prescription_button, &QPushButton::clicked, this,
          &ExaminationForm::editPrescription);
  connect(remove_button, &QPushButton::clicked, this,
          &ExaminationForm::removePrescription);
  auto *prescription_row = new QHBoxLayout();
  prescription_row->addWidget(new QLabel(QStringLiteral("<b>Рецепта:</b>"),
                                         this));
  prescription_row->addWidget(prescription_label);
  prescription_row->addWidget(prescription_button);
  prescription_row->addWidget(remove_button);
  prescription_row->addStretch();
  showPrescription();

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Издай амбулаторен лист"),
                     QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &ExaminationForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &ExaminationForm::reject);

  auto *layout = new QVBoxLayout(this);
  layout->addLayout(header);
  layout->addWidget(allergy_label);
  layout->addLayout(texts, 1);
  layout->addLayout(diagnosis);
  layout->addLayout(prescription_row);
  layout->addWidget(buttons);
}

void ExaminationForm::loadAppointments() {
  const QDate date = examined_edit->date();
  day_appointments.clear();
  appointment_combo->clear();
  try {
    for (const Appointment &appointment :
         context.getAppointmentRepository().findActiveForPatient(
             patient.getId(), date)) {
      if (appointment.getStart().date() == date) {
        day_appointments.append(appointment);
        appointment_combo->addItem(appointment.describe(),
                                   appointment.getId());
      }
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  appointment_combo->addItem(QStringLiteral("Без час"), qint64(0));
}

void ExaminationForm::appointmentChosen() {
  const qint64 id = appointment_combo->currentData().toLongLong();
  for (const Appointment &appointment : day_appointments) {
    if (appointment.getId() == id) {
      doctor_combo->setCurrentIndex(
          doctor_combo->findData(appointment.getDoctorId()));
      doctor_combo->setEnabled(false);
      return;
    }
  }
  doctor_combo->setEnabled(true);
}

void ExaminationForm::searchCodes(const QString &text) {
  code_model->clear();
  try {
    for (const Catalog::CodeEntry &entry :
         context.getIcdCatalog().search(text, code_limit)) {
      auto *item = new QStandardItem(entry.code + QStringLiteral(" ") +
                                     entry.description);
      item->setData(entry.code, code_role);
      code_model->appendRow(item);
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  completer->complete();
}

void ExaminationForm::showDiagnosisName() {
  try {
    diagnosis_label->setText(
        Diagnosis(code_edit->text(), context.getIcdCatalog()).getName());
  } catch (const MedicalOfficeException &) {
    diagnosis_label->clear();
  }
}

void ExaminationForm::editPrescription() {
  PrescriptionDialog dialog(prescription, patient, this);
  if (dialog.exec() == QDialog::Accepted) {
    prescription = dialog.getPrescription();
    showPrescription();
  }
}

void ExaminationForm::removePrescription() {
  prescription.reset();
  showPrescription();
}

void ExaminationForm::showPrescription() {
  if (!prescription) {
    prescription_label->setText(QStringLiteral("Без рецепта"));
    return;
  }
  const qsizetype count = prescription->getMedications().size();
  prescription_label->setText(
      QStringLiteral("%1, %2 %3")
          .arg(prescription->getMode() ==
                       Prescription::DispensingMode::Single
                   ? QStringLiteral("еднократна")
                   : QStringLiteral("многократна (%1 отпускания)")
                         .arg(prescription->getDispensings()))
          .arg(count)
          .arg(count == 1 ? QStringLiteral("лекарство")
                          : QStringLiteral("лекарства")));
}

void ExaminationForm::accept() {
  try {
    const qint64 appointment_id =
        appointment_combo->currentData().toLongLong();
    const Diagnosis diagnosis(code_edit->text(), context.getIcdCatalog());
    const MedicalExamination examination(
        patient.getId(), selectedDoctorId(doctor_combo), appointment_id,
        examined_edit->dateTime(), symptoms_edit->toPlainText(),
        anamnesis_edit->toPlainText(), objective_edit->toPlainText(),
        diagnosis, treatment_edit->toPlainText(), prescription);
    if (appointment_id != 0) {
      const std::optional<Appointment> appointment =
          context.getAppointmentRepository().find(appointment_id);
      if (appointment) {
        examination.verifyAppointment(*appointment);
      }
    }
    context.getExaminationRepository().insert(examination);
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
