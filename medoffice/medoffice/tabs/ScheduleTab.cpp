#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <libmedoffice/tasks/IcdImportTask.h>
#include <medoffice/AppointmentActions.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/AppointmentForm.h>
#include <medoffice/forms/ExaminationForm.h>
#include <medoffice/tabs/ScheduleTab.h>
#include <medoffice/widgets/DoctorCombo.h>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QSet>
#include <QStringList>
#include <QVBoxLayout>
namespace medoffice::gui {

ScheduleTab::ScheduleTab(AppContext &context_arg, QWidget *parent)
    : QWidget(parent), context(context_arg),
      doctor_combo(new QComboBox(this)), calendar(new QCalendarWidget(this)),
      title_label(new QLabel(this)), model(new AgendaModel(this)),
      table(new QTableView(this)),
      book_button(new QPushButton(QStringLiteral("Запази час..."), this)),
      cancel_button(new QPushButton(QStringLiteral("Откажи час"), this)),
      move_button(new QPushButton(QStringLiteral("Премести..."), this)),
      examine_button(new QPushButton(QStringLiteral("Прегледай..."), this)),
      doctor() {
  calendar->setFirstDayOfWeek(Qt::Monday);
  calendar->setGridVisible(true);
  calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
  auto *today_button = new QPushButton(QStringLiteral("Днес"), this);
  connect(today_button, &QPushButton::clicked, this,
          [this] { calendar->setSelectedDate(QDate::currentDate()); });
  connect(doctor_combo, &QComboBox::currentIndexChanged, this,
          &ScheduleTab::loadAgenda);
  connect(calendar, &QCalendarWidget::selectionChanged, this,
          &ScheduleTab::loadAgenda);

  table->setModel(model);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSelectionMode(QAbstractItemView::SingleSelection);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->horizontalHeader()->setStretchLastSection(true);
  table->verticalHeader()->hide();
  connect(table->selectionModel(), &QItemSelectionModel::selectionChanged,
          this, &ScheduleTab::updateButtons);
  connect(table, &QTableView::doubleClicked, this, &ScheduleTab::book);
  connect(book_button, &QPushButton::clicked, this, &ScheduleTab::book);
  connect(cancel_button, &QPushButton::clicked, this,
          &ScheduleTab::cancelSelected);
  connect(move_button, &QPushButton::clicked, this,
          &ScheduleTab::moveSelected);
  connect(examine_button, &QPushButton::clicked, this,
          &ScheduleTab::examineSelected);
  TaskManager *tasks = &context.getTaskManager();
  connect(tasks, &TaskManager::taskFinished, this,
          &ScheduleTab::updateButtons);
  connect(tasks, &TaskManager::taskFailed, this, &ScheduleTab::updateButtons);

  auto *left = new QVBoxLayout();
  left->addWidget(new QLabel(QStringLiteral("Лекар:"), this));
  left->addWidget(doctor_combo);
  left->addWidget(calendar);
  left->addWidget(today_button);
  left->addStretch();
  auto *buttons = new QHBoxLayout();
  buttons->addWidget(book_button);
  buttons->addWidget(cancel_button);
  buttons->addWidget(move_button);
  buttons->addWidget(examine_button);
  buttons->addStretch();
  auto *right = new QVBoxLayout();
  right->addWidget(title_label);
  right->addWidget(table);
  right->addLayout(buttons);
  auto *layout = new QHBoxLayout(this);
  layout->addLayout(left);
  layout->addLayout(right, 1);
  updateButtons();
}

void ScheduleTab::reload() {
  try {
    fillDoctorCombo(doctor_combo,
                    context.getDoctorRepository().search(QString()));
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  loadAgenda();
}

void ScheduleTab::loadAgenda() {
  doctor.reset();
  model->clear();
  title_label->clear();
  try {
    const qint64 doctor_id = selectedDoctorId(doctor_combo);
    if (doctor_id != 0) {
      doctor = context.getDoctorRepository().find(doctor_id);
    }
    if (!doctor) {
      title_label->setText(QStringLiteral("Няма въведени лекари."));
      updateButtons();
      return;
    }
    const QDate date = calendar->selectedDate();
    const QList<Appointment> appointments =
        context.getAppointmentRepository().findForDoctorOn(doctor_id, date);
    const AppointmentsScheduler scheduler(*doctor, appointments);
    const QList<TimeInterval> working = scheduler.getWorkingIntervals(date);
    QSet<qint64> outside_ids;
    for (const Appointment &appointment :
         scheduler.findOutsideWorkingHours()) {
      outside_ids.insert(appointment.getId());
    }
    QHash<qint64, Patient> patients;
    for (const Appointment &appointment : appointments) {
      const qint64 patient_id = appointment.getPatientId();
      if (!patients.contains(patient_id)) {
        if (const std::optional<Patient> patient =
                context.getPatientRepository().find(patient_id)) {
          patients.insert(patient_id, *patient);
        }
      }
    }
    model->setDay(working.isEmpty(), appointments,
                  scheduler.getFreeIntervals(date), outside_ids, patients);
    table->resizeColumnsToContents();

    QStringList hours;
    for (const TimeInterval &interval : working) {
      hours.append(intervalText(interval));
    }
    title_label->setText(
        QStringLiteral("<b>д-р %1 — %2, %3</b> (%4)")
            .arg(doctor->getFullName().toHtmlEscaped(),
                 dayText(static_cast<Qt::DayOfWeek>(date.dayOfWeek())),
                 dateText(date),
                 hours.isEmpty()
                     ? QStringLiteral("неработен ден")
                     : QStringLiteral("работи ") +
                           hours.join(QStringLiteral(", "))));
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  updateButtons();
}

int ScheduleTab::selectedRow() const {
  const QModelIndexList rows = table->selectionModel()->selectedRows();
  return rows.isEmpty() ? -1 : rows.first().row();
}

const Appointment *ScheduleTab::selectedAppointment() const {
  const int row = selectedRow();
  return row >= 0 ? model->getAppointment(row) : nullptr;
}

void ScheduleTab::updateButtons() {
  const int row = selectedRow();
  const Appointment *appointment = selectedAppointment();
  book_button->setEnabled(row >= 0 && model->getGap(row).has_value());
  cancel_button->setEnabled(appointment && appointment->canBeCancelled());
  move_button->setEnabled(appointment && appointment->canBeRescheduled());
  examine_button->setEnabled(
      appointment && appointment->isActive() &&
      !context.getTaskManager().isRunning(IcdImportTask::fixedSignature()));
}

void ScheduleTab::book() {
  const int row = selectedRow();
  if (row < 0 || !doctor) {
    return;
  }
  const std::optional<TimeInterval> gap = model->getGap(row);
  if (!gap) {
    return;
  }
  AppointmentForm form(context, *doctor, calendar->selectedDate(),
                       gap->getStart(), this);
  if (form.exec() == QDialog::Accepted) {
    loadAgenda();
  }
}

void ScheduleTab::cancelSelected() {
  const Appointment *appointment = selectedAppointment();
  if (appointment && cancelAppointment(this, context, *appointment)) {
    loadAgenda();
  }
}

void ScheduleTab::moveSelected() {
  const Appointment *appointment = selectedAppointment();
  if (appointment && moveAppointment(this, context, *appointment)) {
    loadAgenda();
  }
}

void ScheduleTab::examineSelected() {
  const Appointment *appointment = selectedAppointment();
  if (!appointment || !doctor) {
    return;
  }
  try {
    const std::optional<Patient> patient =
        context.getPatientRepository().find(appointment->getPatientId());
    if (!patient) {
      return;
    }
    ExaminationForm form(context, *patient, *doctor, *appointment, this);
    form.exec();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
