#include <medoffice/AppointmentActions.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/forms/AppointmentForm.h>
#include <QMessageBox>
#include <optional>
namespace medoffice::gui {

bool cancelAppointment(QWidget *parent, AppContext &context,
                       const Appointment &appointment) {
  if (QMessageBox::question(
          parent, QStringLiteral("Отказване на час"),
          QStringLiteral("Да се откаже ли часът %1?")
              .arg(appointment.describe())) != QMessageBox::Yes) {
    return false;
  }
  try {
    std::optional<Appointment> stored =
        context.getAppointmentRepository().find(appointment.getId());
    if (!stored) {
      return false;
    }
    stored->cancel();
    context.getAppointmentRepository().updateStatus(*stored);
    return true;
  } catch (const MedicalOfficeException &e) {
    showError(parent, e);
    return false;
  }
}

bool moveAppointment(QWidget *parent, AppContext &context,
                     const Appointment &appointment) {
  try {
    const std::optional<Patient> patient =
        context.getPatientRepository().find(appointment.getPatientId());
    const std::optional<Doctor> doctor =
        context.getDoctorRepository().find(appointment.getDoctorId());
    if (!patient || !doctor) {
      return false;
    }
    AppointmentForm form(context, appointment, *patient, *doctor, parent);
    return form.exec() == QDialog::Accepted;
  } catch (const MedicalOfficeException &e) {
    showError(parent, e);
    return false;
  }
}

} // namespace medoffice::gui
