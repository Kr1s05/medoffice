#include <medoffice/ErrorBox.h>
#include <QMessageBox>
namespace medoffice::gui {

void showError(QWidget *parent, const MedicalOfficeException &e) {
  showError(parent, e.getMessage());
}

void showError(QWidget *parent, const QString &message) {
  QMessageBox::warning(parent, QStringLiteral("Грешка"), message);
}

} // namespace medoffice::gui
