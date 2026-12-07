#ifndef MEDOFFICE_DOCTOR_FORM_H
#define MEDOFFICE_DOCTOR_FORM_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <medoffice/AppContext.h>
#include <QComboBox>
#include <QDialog>
#include <QGroupBox>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <optional>
namespace medoffice::gui {
// stays open after saving; working hours unlock once the doctor exists
class DoctorForm : public QDialog {
  Q_OBJECT

public:
  DoctorForm(AppContext &context_arg, const std::optional<Doctor> &doctor_arg,
             QWidget *parent);

private:
  AppContext &context;
  // nullopt until first saved
  std::optional<Doctor> doctor;
  QLineEdit *first_name_edit;
  QLineEdit *middle_name_edit;
  QLineEdit *last_name_edit;
  QLineEdit *phone_edit;
  QLineEdit *address_edit;
  QLineEdit *uin_edit;
  QComboBox *specialty_combo;
  QSpinBox *duration_spin;
  QGroupBox *hours_box;
  QListWidget *hours_list;

  // throws ValidationException if the text isn't in the list
  Specialty chosenSpecialty() const;
  void showSaved();
  void save();
  void addInterval();
  void editInterval();
  void removeInterval();
  // saves the hours, then warns about appointments now outside them
  void storeWorkingHours(const WorkingHours &hours);
  void warnOutsideWorkingHours();
};
} // namespace medoffice::gui
#endif
