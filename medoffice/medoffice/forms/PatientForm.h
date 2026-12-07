#ifndef MEDOFFICE_PATIENT_FORM_H
#define MEDOFFICE_PATIENT_FORM_H
#include <libmedoffice/domain/patient/Patient.h>
#include <medoffice/AppContext.h>
#include <QDialog>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <optional>
namespace medoffice::gui {
// stays open after saving; allergies and conditions need a saved patient
class PatientForm : public QDialog {
  Q_OBJECT

public:
  PatientForm(AppContext &context_arg,
              const std::optional<Patient> &patient_arg, QWidget *parent);

private:
  AppContext &context;
  // last saved state
  std::optional<Patient> patient;
  QLineEdit *first_name_edit;
  QLineEdit *middle_name_edit;
  QLineEdit *last_name_edit;
  QLineEdit *egn_edit;
  QLabel *egn_warning;
  QLabel *birth_label;
  QLineEdit *phone_edit;
  QLineEdit *address_edit;
  QGroupBox *allergy_box;
  QListWidget *allergy_list;
  QGroupBox *condition_box;
  QListWidget *condition_list;

  QGroupBox *createListBox(const QString &title, QListWidget *list,
                           void (PatientForm::*add)(),
                           void (PatientForm::*edit)(),
                           void (PatientForm::*remove)());
  void showSaved();
  void save();
  // only keeps the copy if saving worked
  void store(const Patient &changed);
  void addAllergy();
  void editAllergy();
  void removeAllergy();
  void addCondition();
  void editCondition();
  void removeCondition();
};
} // namespace medoffice::gui
#endif
