#ifndef MEDOFFICE_CONDITION_FORM_H
#define MEDOFFICE_CONDITION_FORM_H
#include <libmedoffice/domain/patient/Condition.h>
#include <QCheckBox>
#include <QDateEdit>
#include <QDialog>
#include <QLineEdit>
#include <optional>
namespace medoffice::gui {
class ConditionForm : public QDialog {
  Q_OBJECT

public:
  ConditionForm(const std::optional<Condition> &condition_arg,
                QWidget *parent);

  const Condition &getCondition() const;

public slots:
  void accept() override;

private:
  std::optional<Condition> condition;
  QLineEdit *description_edit;
  QDateEdit *start_edit;
  QCheckBox *unknown_check;
};
} // namespace medoffice::gui
#endif
