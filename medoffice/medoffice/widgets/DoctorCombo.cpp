#include <medoffice/Texts.h>
#include <medoffice/widgets/DoctorCombo.h>
#include <QSignalBlocker>
namespace medoffice::gui {

void fillDoctorCombo(QComboBox *combo, const QList<Doctor> &doctors,
                     const QString &first_item) {
  const QSignalBlocker blocker(combo);
  const qint64 selected = selectedDoctorId(combo);
  combo->clear();
  if (!first_item.isEmpty()) {
    combo->addItem(first_item, qint64(0));
  }
  for (const Doctor &doctor : doctors) {
    combo->addItem(doctorText(doctor), doctor.getId());
  }
  const int item = combo->findData(selected);
  combo->setCurrentIndex(item >= 0 ? item : 0);
}

qint64 selectedDoctorId(const QComboBox *combo) {
  return combo->currentData().toLongLong();
}

} // namespace medoffice::gui
