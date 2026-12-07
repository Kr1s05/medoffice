#ifndef MEDOFFICE_EXAMINATION_FORM_H
#define MEDOFFICE_EXAMINATION_FORM_H
#include <libmedoffice/domain/Appointment.h>
#include <libmedoffice/domain/doctor/Doctor.h>
#include <libmedoffice/domain/examination/Prescription.h>
#include <libmedoffice/domain/patient/Patient.h>
#include <medoffice/AppContext.h>
#include <QComboBox>
#include <QCompleter>
#include <QDateTimeEdit>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QPlainTextEdit>
#include <QStandardItemModel>
#include <optional>
namespace medoffice::gui {
// issues an outpatient sheet
class ExaminationForm : public QDialog {
  Q_OBJECT

public:
  // from an agenda row, everything is fixed
  ExaminationForm(AppContext &context_arg, const Patient &patient_arg,
                  const Doctor &doctor_arg, const Appointment &appointment_arg,
                  QWidget *parent);
  // from the Patients tab, pick an appointment or walk-in
  ExaminationForm(AppContext &context_arg, const Patient &patient_arg,
                  QWidget *parent);

public slots:
  void accept() override;

private:
  AppContext &context;
  Patient patient;
  // empty when opened from the agenda
  QList<Appointment> day_appointments;
  QComboBox *appointment_combo;
  QComboBox *doctor_combo;
  QDateTimeEdit *examined_edit;
  QPlainTextEdit *symptoms_edit;
  QPlainTextEdit *anamnesis_edit;
  QPlainTextEdit *objective_edit;
  QPlainTextEdit *treatment_edit;
  QLineEdit *code_edit;
  QLabel *diagnosis_label;
  // filled from the library search as you type
  QStandardItemModel *code_model;
  QCompleter *completer;
  std::optional<Prescription> prescription;
  QLabel *prescription_label;

  void setUp();
  void loadAppointments();
  // an appointment fixes the doctor, "Без час" lets you pick
  void appointmentChosen();
  void searchCodes(const QString &text);
  void showDiagnosisName();
  void editPrescription();
  void removePrescription();
  void showPrescription();
};
} // namespace medoffice::gui
#endif
