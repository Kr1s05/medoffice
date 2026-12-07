#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/CancelSheetForm.h>
#include <QDialogButtonBox>
#include <QLabel>
#include <QVBoxLayout>
#include <optional>
namespace medoffice::gui {

CancelSheetForm::CancelSheetForm(AppContext &context_arg,
                                 const MedicalExamination &examination_arg,
                                 QWidget *parent)
    : QDialog(parent), context(context_arg),
      number(examination_arg.getNumber()),
      reason_edit(new QPlainTextEdit(this)) {
  setWindowTitle(QStringLiteral("Анулиране на амбулаторен лист"));
  resize(420, 260);

  auto *buttons = new QDialogButtonBox(this);
  buttons->addButton(QStringLiteral("Анулирай"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QStringLiteral("Отказ"), QDialogButtonBox::RejectRole);
  connect(buttons, &QDialogButtonBox::accepted, this, &CancelSheetForm::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &CancelSheetForm::reject);

  auto *layout = new QVBoxLayout(this);
  layout->addWidget(new QLabel(
      QStringLiteral("<b>Амбулаторен лист № %1 от %2</b>")
          .arg(number)
          .arg(dateTimeText(examination_arg.getExaminedAt())),
      this));
  layout->addWidget(new QLabel(
      QStringLiteral("Анулирането не може да бъде отменено. Причина:"), this));
  layout->addWidget(reason_edit);
  layout->addWidget(buttons);
}

void CancelSheetForm::accept() {
  try {
    std::optional<MedicalExamination> examination =
        context.getExaminationRepository().find(number);
    if (!examination) {
      return;
    }
    examination->cancel(reason_edit->toPlainText());
    context.getExaminationRepository().updateCancellation(*examination);
    QDialog::accept();
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
