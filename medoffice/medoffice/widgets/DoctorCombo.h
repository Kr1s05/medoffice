#ifndef MEDOFFICE_DOCTOR_COMBO_H
#define MEDOFFICE_DOCTOR_COMBO_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <QComboBox>
#include <QList>
#include <QString>
namespace medoffice::gui {
// keeps the current choice if it's still there, no signals while filling
void fillDoctorCombo(QComboBox *combo, const QList<Doctor> &doctors,
                     const QString &first_item = QString());
// 0 if none or first_item
qint64 selectedDoctorId(const QComboBox *combo);
} // namespace medoffice::gui
#endif
