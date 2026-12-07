#ifndef MEDOFFICE_ALLERGY_FORM_H
#define MEDOFFICE_ALLERGY_FORM_H
#include <libmedoffice/domain/patient/Allergy.h>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <optional>
namespace medoffice::gui {
class AllergyForm : public QDialog {
  Q_OBJECT

public:
  // nullopt for a new one
  AllergyForm(const std::optional<Allergy> &allergy_arg, QWidget *parent);

  // only valid after exec() returns Accepted
  const Allergy &getAllergy() const;

public slots:
  void accept() override;

private:
  std::optional<Allergy> allergy;
  QLineEdit *allergen_edit;
  QLineEdit *reaction_edit;
  QComboBox *severity_combo;
};
} // namespace medoffice::gui
#endif
