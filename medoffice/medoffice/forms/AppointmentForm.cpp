#include <libmedoffice/scheduling/AppointmentsScheduler.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/AppointmentForm.h>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
namespace medoffice::gui {

AppointmentForm::AppointmentForm(AppContext &context_arg,
                                 const Doctor &doctor_arg,
                                 const QDate &date_arg, const QTime &start_arg,
                                 QWidget *parent)
    : QDialog(parent), context(context_arg), doctor(doctor_arg),
      appointment(),
      picker(new PatientPicker(context.getPatientRepository(), this)),
      date_edit(new QDateEdit(date_arg, this)),
      start_edit(new QTimeEdit(start_arg, this)),
      duration_spin(new QSpinBox(this)), save_button(nullptr) {
  setWindowTitle(QStringLiteral("Запазване на час"));
  setUp(picker);
  date_edit->setEnabled(false);
  duration_spin->setValue(doctor.getDefaultAppointmentDuration());
  save_button->setEnabled(false);
  connect(picker, &PatientPicker::patientChanged, this,
          [this] { save_button->setEnabled(picker->getPatientId() != 0); });
}

AppointmentForm::AppointmentForm(AppContext &context_arg,
                                 const Appointment &appointment_arg,
                                 const Patient &patient_arg,
                                 const Doctor &doctor_arg, QWidget *parent)
    : QDialog(parent), context(context_arg), doctor(doctor_arg),
      appointment(appointment_arg), picker(nullptr),
      date_edit(new QDateEdit(appointment_arg.getStart().date(), this)),
      start_edit(new QTimeEdit(appointment_arg.getStart().time(), this)),
      duration_spin(new QSpinBox(this)), save_button(nullptr) {
  setWindowTitle(QStringLiteral("Преместване на час"));
  setUp(new QLabel(patientText(patient_arg), this));
  duration_spin->setValue(appointment_arg.getDuration());
}

void AppointmentForm::setUp(QWidget *patient_widget) {
  date_edit->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
  date_edit->setCalendarPopup(true);
  start_edit->setDisplayFormat(QStringLiteral("HH:mm"));
  duration_spin->setRange(5, 120);
  duration_spin->setSingleStep(5);
  duration_spin->setSuffix(QStringLiteral(" мин"));

  auto *buttons = new QDialogButtonBox(this);
  save_button = buttons->addButton(QStringLiteral("Запази"),
                                  QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &AppointmentForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &AppointmentForm::reject);

  auto *layout = new QFormLayout(this);
  layout->addRow(QStringLiteral("Пациент:"), patient_widget);
  layout->addRow(QStringLiteral("Лекар:"),
                 new QLabel(doctorText(doctor), this));
  layout->addRow(QStringLiteral("Дата:"), date_edit);
  layout->addRow(QStringLiteral("Начало:"), start_edit);
  layout->addRow(QStringLiteral("Продължителност:"), duration_spin);
  layout->addRow(buttons);
}

void AppointmentForm::validateBooking(const Appointment &booked) const {
  const AppointmentsScheduler scheduler(
      doctor, context.getAppointmentRepository().findForScheduling(
                  doctor.getId(), booked.getPatientId(),
                  booked.getStart().date()));
  scheduler.validateBooking(booked);
}

void AppointmentForm::accept() {
  try {
    const QDateTime start(date_edit->date(), start_edit->time());
    if (!appointment) {
      const Appointment booked(picker->getPatientId(), doctor.getId(), start,
                               duration_spin->value());
      validateBooking(booked);
      context.getAppointmentRepository().insert(booked);
    } else {
      std::optional<Appointment> moved =
          context.getAppointmentRepository().find(appointment->getId());
      if (!moved) {
        return;
      }
      moved->reschedule(start, duration_spin->value());
      validateBooking(*moved);
      context.getAppointmentRepository().updateTime(*moved);
    }
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
