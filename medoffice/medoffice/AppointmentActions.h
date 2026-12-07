#ifndef MEDOFFICE_APPOINTMENT_ACTIONS_H
#define MEDOFFICE_APPOINTMENT_ACTIONS_H
#include <libmedoffice/domain/Appointment.h>
#include <medoffice/AppContext.h>
#include <QWidget>
namespace medoffice::gui {
// appointment actions for the agenda and the patient's list; true if changed

bool cancelAppointment(QWidget *parent, AppContext &context,
                       const Appointment &appointment);
bool moveAppointment(QWidget *parent, AppContext &context,
                     const Appointment &appointment);
} // namespace medoffice::gui
#endif
