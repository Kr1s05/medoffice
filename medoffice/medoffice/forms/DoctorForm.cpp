#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/DoctorForm.h>
#include <medoffice/forms/IntervalForm.h>
#include <QCompleter>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>
namespace medoffice::gui {
namespace {

// item data: the day and the index within the day
constexpr int day_role = Qt::UserRole;
constexpr int index_role = Qt::UserRole + 1;
constexpr int new_doctor_duration = 20;

} // namespace

DoctorForm::DoctorForm(AppContext &context_arg,
                       const std::optional<Doctor> &doctor_arg,
                       QWidget *parent)
    : QDialog(parent), context(context_arg), doctor(doctor_arg),
      first_name_edit(new QLineEdit(this)),
      middle_name_edit(new QLineEdit(this)),
      last_name_edit(new QLineEdit(this)), phone_edit(new QLineEdit(this)),
      address_edit(new QLineEdit(this)), uin_edit(new QLineEdit(this)),
      specialty_combo(new QComboBox(this)), duration_spin(new QSpinBox(this)),
      hours_box(new QGroupBox(QStringLiteral("Работно време"), this)),
      hours_list(new QListWidget(this)) {
  setWindowTitle(QStringLiteral("Лекар"));
  resize(520, 600);

  for (const Catalog::CodeEntry &entry :
       context.getSpecialtyCatalog().getEntries()) {
    specialty_combo->addItem(entry.code + QStringLiteral(" ") +
                                 entry.description,
                             entry.code);
  }
  specialty_combo->setEditable(true);
  specialty_combo->setInsertPolicy(QComboBox::NoInsert);
  specialty_combo->completer()->setFilterMode(Qt::MatchContains);
  specialty_combo->completer()->setCompletionMode(
      QCompleter::PopupCompletion);
  specialty_combo->setCurrentIndex(-1);

  duration_spin->setRange(5, 120);
  duration_spin->setSingleStep(5);
  duration_spin->setSuffix(QStringLiteral(" мин"));
  duration_spin->setValue(new_doctor_duration);
  if (doctor) {
    first_name_edit->setText(doctor->getFirstName());
    middle_name_edit->setText(doctor->getMiddleName());
    last_name_edit->setText(doctor->getLastName());
    phone_edit->setText(doctor->getPhone());
    address_edit->setText(doctor->getAddress());
    uin_edit->setText(doctor->getUin());
    const int item =
        specialty_combo->findData(doctor->getSpecialty().getCode());
    specialty_combo->setCurrentIndex(item);
    if (item < 0) {
      // code not in the catalog anymore: shown, but saving fails
      specialty_combo->setEditText(doctor->getSpecialty().getCode() +
                                   QStringLiteral(" ") +
                                   doctor->getSpecialty().getName());
    }
    duration_spin->setValue(doctor->getDefaultAppointmentDuration());
  }

  auto *add_button = new QPushButton(QStringLiteral("Добави..."), hours_box);
  auto *edit_button = new QPushButton(QStringLiteral("Промени..."), hours_box);
  auto *remove_button = new QPushButton(QStringLiteral("Премахни"), hours_box);
  connect(add_button, &QPushButton::clicked, this, &DoctorForm::addInterval);
  connect(edit_button, &QPushButton::clicked, this, &DoctorForm::editInterval);
  connect(remove_button, &QPushButton::clicked, this,
          &DoctorForm::removeInterval);
  connect(hours_list, &QListWidget::itemDoubleClicked, this,
          &DoctorForm::editInterval);
  auto *button_column = new QVBoxLayout();
  button_column->addWidget(add_button);
  button_column->addWidget(edit_button);
  button_column->addWidget(remove_button);
  button_column->addStretch();
  auto *hint = new QLabel(QStringLiteral("Ден без интервал = почивен ден."),
                          hours_box);
  hint->setStyleSheet(QStringLiteral("color: gray"));
  auto *hours_layout = new QGridLayout(hours_box);
  hours_layout->addWidget(hours_list, 0, 0);
  hours_layout->addLayout(button_column, 0, 1);
  hours_layout->addWidget(hint, 1, 0, 1, 2);

  auto *buttons = new QDialogButtonBox(this);
  QPushButton *save_button =
      buttons->addButton(QStringLiteral("Запази"), QDialogButtonBox::ApplyRole);
  buttons->addButton(QStringLiteral("Затвори"), QDialogButtonBox::RejectRole);
  connect(save_button, &QPushButton::clicked, this, &DoctorForm::save);
  connect(buttons, &QDialogButtonBox::rejected, this, &DoctorForm::reject);

  auto *fields = new QFormLayout();
  fields->addRow(QStringLiteral("Име:"), first_name_edit);
  fields->addRow(QStringLiteral("Презиме:"), middle_name_edit);
  fields->addRow(QStringLiteral("Фамилия:"), last_name_edit);
  fields->addRow(QStringLiteral("Телефон:"), phone_edit);
  fields->addRow(QStringLiteral("Адрес:"), address_edit);
  fields->addRow(QStringLiteral("УИН:"), uin_edit);
  fields->addRow(QStringLiteral("Специалност:"), specialty_combo);
  fields->addRow(QStringLiteral("Час по подразбиране:"), duration_spin);
  auto *layout = new QVBoxLayout(this);
  layout->addLayout(fields);
  layout->addWidget(hours_box);
  layout->addWidget(buttons);
  showSaved();
}

Specialty DoctorForm::chosenSpecialty() const {
  const int item = specialty_combo->findText(specialty_combo->currentText());
  const QString code =
      item < 0 ? QString() : specialty_combo->itemData(item).toString();
  return Specialty(code, context.getSpecialtyCatalog());
}

void DoctorForm::showSaved() {
  hours_box->setEnabled(doctor.has_value());
  hours_list->clear();
  if (!doctor) {
    return;
  }
  for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
    const QList<TimeInterval> &intervals =
        doctor->getWorkingHours().viewHoursOnDay(
            static_cast<Qt::DayOfWeek>(day));
    for (qsizetype i = 0; i < intervals.size(); ++i) {
      auto *item = new QListWidgetItem(
          dayText(static_cast<Qt::DayOfWeek>(day)) + QStringLiteral(" ") +
              intervalText(intervals.at(i)),
          hours_list);
      item->setData(day_role, day);
      item->setData(index_role, i);
    }
  }
}

void DoctorForm::save() {
  try {
    if (!doctor) {
      const qint64 id = context.getDoctorRepository().insert(
          Doctor(first_name_edit->text(), middle_name_edit->text(),
                 last_name_edit->text(), phone_edit->text(),
                 address_edit->text(), uin_edit->text(), chosenSpecialty(),
                 duration_spin->value()));
      doctor = context.getDoctorRepository().find(id);
    } else {
      Doctor changed = *doctor;
      changed.setFirstName(first_name_edit->text());
      changed.setMiddleName(middle_name_edit->text());
      changed.setLastName(last_name_edit->text());
      changed.setPhone(phone_edit->text());
      changed.setAddress(address_edit->text());
      changed.setUin(uin_edit->text());
      changed.setSpecialty(chosenSpecialty());
      changed.setDefaultAppointmentDuration(duration_spin->value());
      context.getDoctorRepository().update(changed);
      doctor = changed;
    }
    showSaved();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void DoctorForm::addInterval() {
  IntervalForm form(doctor->getWorkingHours(), this);
  if (form.exec() == QDialog::Accepted) {
    storeWorkingHours(form.getWorkingHours());
  }
}

void DoctorForm::editInterval() {
  const QListWidgetItem *item = hours_list->currentItem();
  if (!item) {
    return;
  }
  IntervalForm form(doctor->getWorkingHours(),
                    static_cast<Qt::DayOfWeek>(item->data(day_role).toInt()),
                    item->data(index_role).toLongLong(), this);
  if (form.exec() == QDialog::Accepted) {
    storeWorkingHours(form.getWorkingHours());
  }
}

void DoctorForm::removeInterval() {
  const QListWidgetItem *item = hours_list->currentItem();
  if (!item || QMessageBox::question(
                   this, QStringLiteral("Премахване"),
                   QStringLiteral("Да се премахне ли интервалът „%1“?")
                       .arg(item->text())) != QMessageBox::Yes) {
    return;
  }
  try {
    WorkingHours hours = doctor->getWorkingHours();
    hours.removeInterval(
        static_cast<Qt::DayOfWeek>(item->data(day_role).toInt()),
        item->data(index_role).toLongLong());
    storeWorkingHours(hours);
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void DoctorForm::storeWorkingHours(const WorkingHours &hours) {
  try {
    Doctor changed = *doctor;
    changed.setWorkingHours(hours);
    context.getDoctorRepository().update(changed);
    doctor = changed;
    showSaved();
    warnOutsideWorkingHours();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void DoctorForm::warnOutsideWorkingHours() {
  const AppointmentsScheduler scheduler(
      *doctor, context.getAppointmentRepository().findForScheduling(
                   doctor->getId(), 0, QDate::currentDate()));
  const QList<Appointment> outside = scheduler.findOutsideWorkingHours();
  if (outside.isEmpty()) {
    return;
  }
  QStringList lines;
  for (const Appointment &appointment : outside) {
    lines.append(appointment.describe());
  }
  QMessageBox::warning(
      this, QStringLiteral("Часове извън работното време"),
      QStringLiteral("Тези часове вече са извън работното време. Преместете "
                     "ги или ги откажете:\n") +
          lines.join(QStringLiteral("\n")));
}

} // namespace medoffice::gui
