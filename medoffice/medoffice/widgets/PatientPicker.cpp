#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/widgets/PatientPicker.h>
#include <QVBoxLayout>
namespace medoffice::gui {
namespace {

constexpr int search_pause_ms = 300;
constexpr int list_height = 110;

} // namespace

PatientPicker::PatientPicker(const PatientRepository &patients_arg,
                             QWidget *parent)
    : QWidget(parent), patients(patients_arg),
      search_edit(new QLineEdit(this)), search_timer(new QTimer(this)),
      result_list(new QListWidget(this)) {
  search_edit->setPlaceholderText(
      QStringLiteral("ЕГН (начало) или части от имената"));
  search_edit->setClearButtonEnabled(true);
  search_timer->setSingleShot(true);
  search_timer->setInterval(search_pause_ms);
  connect(search_edit, &QLineEdit::textChanged, search_timer,
          qOverload<>(&QTimer::start));
  connect(search_timer, &QTimer::timeout, this, &PatientPicker::search);
  connect(search_edit, &QLineEdit::returnPressed, this, [this] {
    search_timer->stop();
    search();
  });
  connect(result_list, &QListWidget::currentRowChanged, this,
          &PatientPicker::patientChanged);
  result_list->setFixedHeight(list_height);

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(search_edit);
  layout->addWidget(result_list);
}

qint64 PatientPicker::getPatientId() const {
  const QListWidgetItem *item = result_list->currentItem();
  return item ? item->data(Qt::UserRole).toLongLong() : 0;
}

void PatientPicker::search() {
  result_list->clear();
  if (search_edit->text().trimmed().isEmpty()) {
    return;
  }
  try {
    for (const Patient &patient : patients.search(search_edit->text())) {
      auto *item = new QListWidgetItem(patientText(patient), result_list);
      item->setData(Qt::UserRole, patient.getId());
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

} // namespace medoffice::gui
