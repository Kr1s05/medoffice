#include <libmedoffice/tasks/SpecialtyImportTask.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/DoctorForm.h>
#include <medoffice/tabs/DoctorsTab.h>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QStringList>
#include <QVBoxLayout>
namespace medoffice::gui {

DoctorsTab::DoctorsTab(AppContext &context_arg, QWidget *parent)
    : QWidget(parent), context(context_arg),
      model(new DoctorTableModel(this)),
      proxy(new QSortFilterProxyModel(this)), table(new QTableView(this)),
      details_box(new QGroupBox(this)), uin_label(new QLabel(this)),
      specialty_label(new QLabel(this)), duration_label(new QLabel(this)),
      phone_label(new QLabel(this)), address_label(new QLabel(this)),
      hours_label(new QLabel(this)),
      new_button(new QPushButton(QStringLiteral("+ Нов лекар..."), this)),
      edit_button(new QPushButton(QStringLiteral("Редактирай..."), this)) {
  connect(new_button, &QPushButton::clicked, this, &DoctorsTab::newDoctor);
  TaskManager *tasks = &context.getTaskManager();
  connect(tasks, &TaskManager::taskStarted, this, &DoctorsTab::updateButtons);
  connect(tasks, &TaskManager::taskFinished, this, &DoctorsTab::updateButtons);
  connect(tasks, &TaskManager::taskFailed, this, &DoctorsTab::updateButtons);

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
          this, &DoctorsTab::showDetails);
  connect(table, &QTableView::doubleClicked, this, &DoctorsTab::editDoctor);
  connect(edit_button, &QPushButton::clicked, this, &DoctorsTab::editDoctor);

  specialty_label->setWordWrap(true);
  address_label->setWordWrap(true);
  auto *details = new QFormLayout();
  details->addRow(QStringLiteral("УИН:"), uin_label);
  details->addRow(QStringLiteral("Специалност:"), specialty_label);
  details->addRow(QStringLiteral("Час по подразбиране:"), duration_label);
  details->addRow(QStringLiteral("Телефон:"), phone_label);
  details->addRow(QStringLiteral("Адрес:"), address_label);
  auto *details_layout = new QVBoxLayout(details_box);
  details_layout->addLayout(details);
  details_layout->addWidget(
      new QLabel(QStringLiteral("<b>Работно време:</b>"), this));
  details_layout->addWidget(hours_label);
  details_layout->addStretch();
  details_layout->addWidget(edit_button);
  details_box->setMinimumWidth(360);

  auto *top_row = new QHBoxLayout();
  top_row->addStretch();
  top_row->addWidget(new_button);
  auto *body = new QHBoxLayout();
  body->addWidget(table, 1);
  body->addWidget(details_box);
  auto *layout = new QVBoxLayout(this);
  layout->addLayout(top_row);
  layout->addLayout(body);
  showDetails();
  updateButtons();
}

void DoctorsTab::updateButtons() {
  const bool importing =
      context.getTaskManager().isRunning(SpecialtyImportTask::fixedSignature());
  new_button->setEnabled(!importing);
  edit_button->setEnabled(!importing);
}

void DoctorsTab::reload() {
  try {
    model->setDoctors(context.getDoctorRepository().search(QString()));
    table->resizeColumnsToContents();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  showDetails();
}

const Doctor *DoctorsTab::selectedDoctor() const {
  const QModelIndexList rows = table->selectionModel()->selectedRows();
  if (rows.isEmpty()) {
    return nullptr;
  }
  return &model->getDoctor(proxy->mapToSource(rows.first()).row());
}

void DoctorsTab::showDetails() {
  const Doctor *doctor = selectedDoctor();
  details_box->setEnabled(doctor != nullptr);
  if (!doctor) {
    details_box->setTitle(QStringLiteral("Изберете лекар"));
    for (QLabel *label : {uin_label, specialty_label, duration_label,
                          phone_label, address_label, hours_label}) {
      label->clear();
    }
    return;
  }
  details_box->setTitle(QStringLiteral("д-р ") + doctor->getFullName());
  uin_label->setText(doctor->getUin());
  specialty_label->setText(doctor->getSpecialty().getName());
  duration_label->setText(QStringLiteral("%1 мин").arg(
      doctor->getDefaultAppointmentDuration()));
  phone_label->setText(doctor->getPhone());
  address_label->setText(doctor->getAddress());

  QStringList days;
  for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
    QStringList intervals;
    for (const TimeInterval &interval :
         doctor->getWorkingHours().viewHoursOnDay(
             static_cast<Qt::DayOfWeek>(day))) {
      intervals.append(intervalText(interval));
    }
    days.append(dayText(static_cast<Qt::DayOfWeek>(day)) +
                QStringLiteral(": ") +
                (intervals.isEmpty() ? QStringLiteral("почивен")
                                     : intervals.join(QStringLiteral(", "))));
  }
  hours_label->setText(days.join(QStringLiteral("\n")));
}

void DoctorsTab::newDoctor() {
  DoctorForm form(context, std::nullopt, this);
  form.exec();
  reload();
}

void DoctorsTab::editDoctor() {
  const Doctor *selected = selectedDoctor();
  if (!selected) {
    return;
  }
  try {
    const std::optional<Doctor> doctor =
        context.getDoctorRepository().find(selected->getId());
    if (!doctor) {
      return;
    }
    DoctorForm form(context, doctor, this);
    form.exec();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  reload();
}

} // namespace medoffice::gui
