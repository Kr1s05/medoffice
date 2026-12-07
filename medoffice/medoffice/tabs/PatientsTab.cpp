#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <libmedoffice/tasks/IcdImportTask.h>
#include <libmedoffice/tasks/MedicalRecordPdfTask.h>
#include <medoffice/AppointmentActions.h>
#include <medoffice/Colors.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/ExaminationForm.h>
#include <medoffice/forms/PatientForm.h>
#include <medoffice/tabs/PatientsTab.h>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSet>
#include <QStandardPaths>
#include <QStringList>
#include <QVBoxLayout>
#include <memory>
namespace medoffice::gui {
namespace {

constexpr int search_pause_ms = 300;

} // namespace

PatientsTab::PatientsTab(AppContext &context_arg, QWidget *parent)
    : QWidget(parent), context(context_arg), search_edit(new QLineEdit(this)),
      search_timer(new QTimer(this)), model(new PatientTableModel(this)),
      proxy(new QSortFilterProxyModel(this)), table(new QTableView(this)),
      details_box(new QGroupBox(this)), egn_label(new QLabel(this)),
      birth_label(new QLabel(this)), sex_label(new QLabel(this)),
      phone_label(new QLabel(this)), address_label(new QLabel(this)),
      allergies_label(new QLabel(this)), conditions_label(new QLabel(this)),
      upcoming_model(new AppointmentListModel(this)),
      upcoming_table(new QTableView(this)),
      cancel_button(new QPushButton(QStringLiteral("Откажи час"), this)),
      move_button(new QPushButton(QStringLiteral("Премести..."), this)),
      edit_button(new QPushButton(QStringLiteral("Редактирай..."), this)),
      examine_button(new QPushButton(QStringLiteral("Нов преглед..."), this)),
      pdf_button(new QPushButton(QStringLiteral("Медицинско досие (PDF)..."),
                                 this)),
      pdf_task(0) {
  search_edit->setPlaceholderText(
      QStringLiteral("ЕГН (начало) или части от имената"));
  search_edit->setClearButtonEnabled(true);
  search_timer->setSingleShot(true);
  search_timer->setInterval(search_pause_ms);
  connect(search_edit, &QLineEdit::textChanged, search_timer,
          qOverload<>(&QTimer::start));
  connect(search_timer, &QTimer::timeout, this, &PatientsTab::reload);
  connect(search_edit, &QLineEdit::returnPressed, this, [this] {
    search_timer->stop();
    reload();
  });
  auto *new_button = new QPushButton(QStringLiteral("+ Нов пациент..."), this);
  connect(new_button, &QPushButton::clicked, this, &PatientsTab::newPatient);

  proxy->setSourceModel(model);
  proxy->setSortLocaleAware(true);
  table->setModel(proxy);
  table->setSortingEnabled(true);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSelectionMode(QAbstractItemView::SingleSelection);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->horizontalHeader()->setStretchLastSection(true);
  table->verticalHeader()->hide();
  connect(table->selectionModel(), &QItemSelectionModel::selectionChanged,
          this, &PatientsTab::showDetails);
  connect(table, &QTableView::doubleClicked, this, &PatientsTab::editPatient);
  connect(edit_button, &QPushButton::clicked, this, &PatientsTab::editPatient);
  connect(examine_button, &QPushButton::clicked, this,
          &PatientsTab::newExamination);
  connect(pdf_button, &QPushButton::clicked, this, &PatientsTab::exportPdf);
  TaskManager *tasks = &context.getTaskManager();
  connect(tasks, &TaskManager::taskStarted, this,
          &PatientsTab::updateTaskButtons);
  connect(tasks, &TaskManager::taskFinished, this, &PatientsTab::pdfFinished);
  connect(tasks, &TaskManager::taskFailed, this, &PatientsTab::pdfFailed);

  upcoming_table->setModel(upcoming_model);
  upcoming_table->setSelectionBehavior(QAbstractItemView::SelectRows);
  upcoming_table->setSelectionMode(QAbstractItemView::SingleSelection);
  upcoming_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  upcoming_table->horizontalHeader()->setStretchLastSection(true);
  upcoming_table->verticalHeader()->hide();
  upcoming_table->setMaximumHeight(140);
  connect(upcoming_table->selectionModel(),
          &QItemSelectionModel::selectionChanged, this,
          &PatientsTab::updateUpcomingButtons);
  connect(cancel_button, &QPushButton::clicked, this,
          &PatientsTab::cancelUpcoming);
  connect(move_button, &QPushButton::clicked, this,
          &PatientsTab::moveUpcoming);

  allergies_label->setWordWrap(true);
  conditions_label->setWordWrap(true);
  address_label->setWordWrap(true);
  auto *details = new QFormLayout();
  details->addRow(QStringLiteral("ЕГН:"), egn_label);
  details->addRow(QStringLiteral("Роден:"), birth_label);
  details->addRow(QStringLiteral("Пол:"), sex_label);
  details->addRow(QStringLiteral("Телефон:"), phone_label);
  details->addRow(QStringLiteral("Адрес:"), address_label);
  auto *details_layout = new QVBoxLayout(details_box);
  details_layout->addLayout(details);
  details_layout->addWidget(allergies_label);
  details_layout->addWidget(
      new QLabel(QStringLiteral("<b>Заболявания:</b>"), this));
  details_layout->addWidget(conditions_label);
  details_layout->addWidget(
      new QLabel(QStringLiteral("<b>Предстоящи часове:</b>"), this));
  details_layout->addWidget(upcoming_table);
  auto *upcoming_buttons = new QHBoxLayout();
  upcoming_buttons->addWidget(cancel_button);
  upcoming_buttons->addWidget(move_button);
  upcoming_buttons->addStretch();
  details_layout->addLayout(upcoming_buttons);
  details_layout->addStretch();
  details_layout->addWidget(edit_button);
  details_layout->addWidget(examine_button);
  details_layout->addWidget(pdf_button);
  details_box->setMinimumWidth(360);

  auto *search_row = new QHBoxLayout();
  search_row->addWidget(new QLabel(QStringLiteral("Търсене:"), this));
  search_row->addWidget(search_edit);
  search_row->addWidget(new_button);
  auto *body = new QHBoxLayout();
  body->addWidget(table, 1);
  body->addWidget(details_box);
  auto *layout = new QVBoxLayout(this);
  layout->addLayout(search_row);
  layout->addLayout(body);
  showDetails();
}

void PatientsTab::reload() {
  try {
    model->setPatients(
        context.getPatientRepository().search(search_edit->text()));
    table->resizeColumnsToContents();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  showDetails();
}

const Patient *PatientsTab::selectedPatient() const {
  const QModelIndexList rows = table->selectionModel()->selectedRows();
  if (rows.isEmpty()) {
    return nullptr;
  }
  return &model->getPatient(proxy->mapToSource(rows.first()).row());
}

void PatientsTab::showDetails() {
  const Patient *patient = selectedPatient();
  details_box->setEnabled(patient != nullptr);
  showUpcoming(patient);
  updateTaskButtons();
  if (!patient) {
    details_box->setTitle(QStringLiteral("Изберете пациент"));
    for (QLabel *label : {egn_label, birth_label, sex_label, phone_label,
                          address_label, allergies_label, conditions_label}) {
      label->clear();
    }
    return;
  }
  details_box->setTitle(patient->getFullName());
  egn_label->setText(patient->identifier());
  birth_label->setText(
      QStringLiteral("%1 (%2 г.)")
          .arg(dateText(patient->getBirthDate()))
          .arg(patient->getAgeOnDate(QDate::currentDate())));
  sex_label->setText(sexText(patient->getSex()));
  phone_label->setText(patient->getPhone());
  address_label->setText(patient->getAddress());

  const QString allergies = allergiesText(*patient);
  allergies_label->setStyleSheet(allergies.isEmpty() ? QString()
                                                     : allergy_style);
  allergies_label->setText(
      QStringLiteral("Алергии: ") +
      (allergies.isEmpty() ? QStringLiteral("няма") : allergies));
  QStringList conditions;
  for (const Condition &condition : patient->getConditions()) {
    conditions.append(conditionText(condition));
  }
  conditions_label->setText(conditions.isEmpty()
                                ? QStringLiteral("няма")
                                : conditions.join(QStringLiteral("\n")));
}

void PatientsTab::newPatient() {
  PatientForm form(context, std::nullopt, this);
  form.exec();
  reload();
}

void PatientsTab::editPatient() {
  const Patient *selected = selectedPatient();
  if (!selected) {
    return;
  }
  try {
    const std::optional<Patient> patient =
        context.getPatientRepository().find(selected->getId());
    if (!patient) {
      return;
    }
    PatientForm form(context, patient, this);
    form.exec();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  reload();
}

void PatientsTab::showUpcoming(const Patient *patient) {
  QList<Appointment> appointments;
  QHash<qint64, QString> doctor_names;
  QSet<qint64> outside_ids;
  try {
    if (patient) {
      appointments = context.getAppointmentRepository().findActiveForPatient(
          patient->getId(), QDate::currentDate());
    }
    // group the appointments by doctor
    QHash<qint64, QList<Appointment>> by_doctor;
    for (const Appointment &appointment : appointments) {
      by_doctor[appointment.getDoctorId()].append(appointment);
    }
    for (auto it = by_doctor.cbegin(); it != by_doctor.cend(); ++it) {
      const std::optional<Doctor> doctor =
          context.getDoctorRepository().find(it.key());
      if (!doctor) {
        continue;
      }
      doctor_names.insert(it.key(),
                          QStringLiteral("д-р ") + doctor->getFullName());
      for (const Appointment &appointment :
           AppointmentsScheduler(*doctor, it.value())
               .findOutsideWorkingHours()) {
        outside_ids.insert(appointment.getId());
      }
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  upcoming_model->setAppointments(appointments, doctor_names, outside_ids);
  upcoming_table->resizeColumnsToContents();
  updateUpcomingButtons();
}

const Appointment *PatientsTab::selectedUpcoming() const {
  const QModelIndexList rows =
      upcoming_table->selectionModel()->selectedRows();
  return rows.isEmpty() ? nullptr
                        : &upcoming_model->getAppointment(rows.first().row());
}

void PatientsTab::updateUpcomingButtons() {
  const Appointment *appointment = selectedUpcoming();
  cancel_button->setEnabled(appointment && appointment->canBeCancelled());
  move_button->setEnabled(appointment && appointment->canBeRescheduled());
}

void PatientsTab::cancelUpcoming() {
  const Appointment *appointment = selectedUpcoming();
  if (appointment && cancelAppointment(this, context, *appointment)) {
    showUpcoming(selectedPatient());
  }
}

void PatientsTab::moveUpcoming() {
  const Appointment *appointment = selectedUpcoming();
  if (appointment && moveAppointment(this, context, *appointment)) {
    showUpcoming(selectedPatient());
  }
}

void PatientsTab::newExamination() {
  const Patient *selected = selectedPatient();
  if (!selected) {
    return;
  }
  try {
    const std::optional<Patient> patient =
        context.getPatientRepository().find(selected->getId());
    if (!patient) {
      return;
    }
    ExaminationForm form(context, *patient, this);
    form.exec();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void PatientsTab::exportPdf() {
  const Patient *patient = selectedPatient();
  if (!patient) {
    return;
  }
  const qint64 patient_id = patient->getId();
  const QString proposed =
      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
      QStringLiteral("/досие-%1.pdf").arg(patient->identifier());
  // empty means the user cancelled
  const QString path = QFileDialog::getSaveFileName(
      this, QStringLiteral("Медицинско досие"), proposed,
      QStringLiteral("PDF (*.pdf)"));
  if (path.isEmpty()) {
    return;
  }
  try {
    pdf_task = context.getTaskManager().start(
        std::make_unique<MedicalRecordPdfTask>(context.getDbPath(),
                                               patient_id, path));
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  updateTaskButtons();
}

void PatientsTab::updateTaskButtons() {
  const Patient *patient = selectedPatient();
  const TaskManager &tasks = context.getTaskManager();
  examine_button->setEnabled(
      patient && !tasks.isRunning(IcdImportTask::fixedSignature()));
  pdf_button->setEnabled(patient && !tasks.isBusy());
}

void PatientsTab::pdfFinished(quint64 id, const QVariant &result) {
  updateTaskButtons();
  if (id == pdf_task) {
    pdf_task = 0;
    emit statusMessage(QStringLiteral("Досието е записано: ") +
                       QDir::toNativeSeparators(result.toString()));
  }
}

void PatientsTab::pdfFailed(quint64 id, const QString &message) {
  updateTaskButtons();
  if (id == pdf_task) {
    pdf_task = 0;
    showError(this, message);
  }
}

} // namespace medoffice::gui
