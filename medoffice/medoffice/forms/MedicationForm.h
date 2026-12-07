#ifndef MEDOFFICE_MEDICATION_FORM_H
#define MEDOFFICE_MEDICATION_FORM_H
#include <libmedoffice/domain/examination/Medication.h>
#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <optional>
namespace medoffice::gui {
// one drug on the prescription, all free text
class MedicationForm : public QDialog {
  Q_OBJECT

public:
  MedicationForm(const std::optional<Medication> &medication_arg,
                 QWidget *parent);

  // valid once exec() returns Accepted
  const Medication &getMedication() const;

public slots:
  void accept() override;

private:
  std::optional<Medication> medication;
  QLineEdit *name_edit;
  QSpinBox *quantity_spin;
  QLineEdit *dose_edit;
  QLineEdit *frequency_edit;
  QLineEdit *duration_edit;
  QLineEdit *note_edit;
};
} // namespace medoffice::gui
#endif
