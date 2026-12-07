#ifndef MEDOFFICE_CANCEL_SHEET_FORM_H
#define MEDOFFICE_CANCEL_SHEET_FORM_H
#include <libmedoffice/domain/examination/MedicalExamination.h>
#include <medoffice/AppContext.h>
#include <QDialog>
#include <QPlainTextEdit>
namespace medoffice::gui {
class CancelSheetForm : public QDialog {
  Q_OBJECT

public:
  CancelSheetForm(AppContext &context_arg,
                  const MedicalExamination &examination_arg, QWidget *parent);

public slots:
  void accept() override;

private:
  AppContext &context;
  qint64 number;
  QPlainTextEdit *reason_edit;
};
} // namespace medoffice::gui
#endif
