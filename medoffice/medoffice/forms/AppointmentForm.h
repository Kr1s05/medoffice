#ifndef MEDOFFICE_APPOINTMENT_FORM_H
#define MEDOFFICE_APPOINTMENT_FORM_H
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/patient/Patient.h>
#include <medoffice/AppContext.h>
#include <medoffice/widgets/PatientPicker.h>
#include <QDateEdit>
#include <QDialog>
#include <QPushButton>
#include <QSpinBox>
#include <QTimeEdit>
#include <optional>
namespace medoffice::gui {
// books a new appointment or moves an existing one
class AppointmentForm : public QDialog {
  Q_OBJECT

public:
  // new appointment, the date can't be changed
  AppointmentForm(AppContext &context_arg, const Doctor &doctor_arg,
                  const QDate &date_arg, const QTime &start_arg,
                  QWidget *parent);
  // move mode, patient and doctor stay the same
  AppointmentForm(AppContext &context_arg, const Appointment &appointment_arg,
                  const Patient &patient_arg, const Doctor &doctor_arg,
                  QWidget *parent);

public slots:
  void accept() override;

private:
  AppContext &context;
  Doctor doctor;
  // nullopt when booking a new one
  std::optional<Appointment> appointment;
  // only used for new appointments
  PatientPicker *picker;
  QDateEdit *date_edit;
  QTimeEdit *start_edit;
  QSpinBox *duration_spin;
  QPushButton *save_button;

  // shared setup for both constructors
  void setUp(QWidget *patient_widget);
  // throws if a booking rule is broken
  void validateBooking(const Appointment &booked) const;
};
} // namespace medoffice::gui
#endif
