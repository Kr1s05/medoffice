#ifndef MEDOFFICE_ERROR_BOX_H
#define MEDOFFICE_ERROR_BOX_H
#include <libmedoffice/exceptions/MedicalOfficeException.h>
#include <QWidget>
namespace medoffice::gui {
void showError(QWidget *parent, const MedicalOfficeException &e);
void showError(QWidget *parent, const QString &message);
} // namespace medoffice::gui
#endif
