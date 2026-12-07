#include <medoffice/ErrorBox.h>
#include <medoffice/Texts.h>
#include <medoffice/forms/CancelSheetForm.h>
#include <medoffice/tabs/ExaminationsTab.h>
#include <medoffice/widgets/DoctorCombo.h>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QStringList>
#include <QVBoxLayout>
#include <algorithm>
#include <optional>
namespace medoffice::gui {
namespace {

constexpr int default_days = 30;
constexpr int max_column_width = 260;

QString html(const QString &text) {
  return text.toHtmlEscaped().replace(QStringLiteral("\n"),
                                      QStringLiteral("<br>"));
}

QString line(const QString &label, const QString &text) {
  return QStringLiteral("<b>%1:</b> %2<br>").arg(label, html(text));
}

} // namespace

ExaminationsTab::ExaminationsTab(AppContext &context_arg, QWidget *parent)
    : QWidget(parent), context(context_arg),
      patient_picker(new PatientPicker(context.getPatientRepository(), this)),
      doctor_combo(new QComboBox(this)), from_edit(new QDateEdit(this)),
      to_edit(new QDateEdit(this)), model(new ExaminationTableModel(this)),
      proxy(new QSortFilterProxyModel(this)), table(new QTableView(this)),
      preview(new QTextBrowser(this)),
      cancel_button(new QPushButton(QStringLiteral("Анулирай..."), this)) {
  for (QDateEdit *edit : {from_edit, to_edit}) {
    edit->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    edit->setCalendarPopup(true);
  }
  from_edit->setDate(QDate::currentDate().addDays(-default_days));
  to_edit->setDate(QDate::currentDate());
  to_edit->setMinimumDate(from_edit->date());
  connect(from_edit, &QDateEdit::dateChanged, to_edit,
          &QDateEdit::setMinimumDate);
  connect(patient_picker, &PatientPicker::patientChanged, this,
          &ExaminationsTab::loadExaminations);
  connect(doctor_combo, &QComboBox::currentIndexChanged, this,
          &ExaminationsTab::loadExaminations);
  connect(from_edit, &QDateEdit::dateChanged, this,
          &ExaminationsTab::loadExaminations);
  connect(to_edit, &QDateEdit::dateChanged, this,
          &ExaminationsTab::loadExaminations);

  proxy->setSourceModel(model);
  proxy->setSortRole(ExaminationTableModel::sort_role);
  proxy->setSortLocaleAware(true);
  table->setModel(proxy);
  table->setSortingEnabled(true);
  table->sortByColumn(-1, Qt::AscendingOrder);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSelectionMode(QAbstractItemView::SingleSelection);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->horizontalHeader()->setStretchLastSection(true);
  table->verticalHeader()->hide();
  connect(table->selectionModel(), &QItemSelectionModel::selectionChanged,
          this, &ExaminationsTab::showPreview);
  connect(cancel_button, &QPushButton::clicked, this,
          &ExaminationsTab::cancelSelected);

  auto *filters = new QGridLayout();
  filters->addWidget(new QLabel(QStringLiteral("Пациент:"), this), 0, 0,
                     Qt::AlignTop);
  filters->addWidget(patient_picker, 0, 1, 3, 1);
  filters->addWidget(new QLabel(QStringLiteral("Лекар:"), this), 0, 2);
  filters->addWidget(doctor_combo, 0, 3, 1, 3);
  filters->addWidget(new QLabel(QStringLiteral("От:"), this), 1, 2);
  filters->addWidget(from_edit, 1, 3);
  filters->addWidget(new QLabel(QStringLiteral("До:"), this), 1, 4);
  filters->addWidget(to_edit, 1, 5);
  filters->setColumnStretch(1, 1);
  filters->setRowStretch(2, 1);
  auto *body = new QHBoxLayout();
  body->addWidget(table, 3);
  body->addWidget(preview, 2);
  auto *buttons = new QHBoxLayout();
  buttons->addWidget(cancel_button);
  buttons->addStretch();
  auto *layout = new QVBoxLayout(this);
  layout->addLayout(filters);
  layout->addLayout(body, 1);
  layout->addLayout(buttons);
  showPreview();
}

void ExaminationsTab::reload() {
  try {
    fillDoctorCombo(doctor_combo,
                    context.getDoctorRepository().search(QString()),
                    QStringLiteral("Всички лекари"));
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  loadExaminations();
}

void ExaminationsTab::loadExaminations() {
  QList<MedicalExamination> examinations;
  QHash<qint64, QString> patient_names;
  QHash<qint64, QString> doctor_names;
  try {
    examinations = context.getExaminationRepository().filter(
        patient_picker->getPatientId(), selectedDoctorId(doctor_combo),
        from_edit->date(), to_edit->date());
    for (const MedicalExamination &examination : examinations) {
      const qint64 patient_id = examination.getPatientId();
      if (!patient_names.contains(patient_id)) {
        const std::optional<Patient> patient =
            context.getPatientRepository().find(patient_id);
        patient_names.insert(patient_id,
                             patient ? patient->getFullName() : QString());
      }
      const qint64 doctor_id = examination.getDoctorId();
      if (!doctor_names.contains(doctor_id)) {
        const std::optional<Doctor> doctor =
            context.getDoctorRepository().find(doctor_id);
        doctor_names.insert(doctor_id, doctor ? QStringLiteral("д-р ") +
                                                    doctor->getFullName()
                                              : QString());
      }
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
  model->setExaminations(examinations, patient_names, doctor_names);
  table->resizeColumnsToContents();
  for (int column = 0; column < model->columnCount(); ++column) {
    table->setColumnWidth(
        column, std::min(table->columnWidth(column), max_column_width));
  }
  showPreview();
}

int ExaminationsTab::selectedRow() const {
  const QModelIndexList rows = table->selectionModel()->selectedRows();
  return rows.isEmpty() ? -1 : proxy->mapToSource(rows.first()).row();
}

void ExaminationsTab::showPreview() {
  const int row = selectedRow();
  const MedicalExamination *examination =
      row >= 0 ? &model->getExamination(row) : nullptr;
  cancel_button->setEnabled(examination && examination->isIssued());
  if (!examination) {
    preview->clear();
    return;
  }
  QString text = QStringLiteral("<h3>Амбулаторен лист № %1</h3>")
                     .arg(examination->getNumber());
  text += line(QStringLiteral("Статус"),
               examination->isIssued() ? QStringLiteral("издаден")
                                       : QStringLiteral("анулиран"));
  if (!examination->isIssued()) {
    text += line(QStringLiteral("Анулиран на"),
                 dateTimeText(examination->getCancelledAt()));
    text += line(QStringLiteral("Причина"), examination->getCancelReason());
  }
  text += line(QStringLiteral("Преглед"),
               dateTimeText(examination->getExaminedAt()));
  text += line(QStringLiteral("Въведен"),
               dateTimeText(examination->getEnteredAt()));
  text += line(QStringLiteral("Пациент"), model->getPatientName(row));
  text += line(QStringLiteral("Лекар"), model->getDoctorName(row));
  text += line(QStringLiteral("Час"), examination->isWalkIn()
                                          ? QStringLiteral("без час")
                                          : QStringLiteral("по записан час"));
  text += QStringLiteral("<br>");
  text += line(QStringLiteral("Симптоми"), examination->getSymptoms());
  text += line(QStringLiteral("Анамнеза"), examination->getAnamnesis());
  text += line(QStringLiteral("Обективно състояние"),
               examination->getObjectiveStatus());
  text += line(QStringLiteral("Диагноза"),
               examination->getDiagnosis().getCode() + QStringLiteral(" ") +
                   examination->getDiagnosis().getName());
  text += line(QStringLiteral("Лечение"), examination->getTreatment());

  const std::optional<Prescription> &prescription =
      examination->getPrescription();
  if (!prescription) {
    text += line(QStringLiteral("Рецепта"), QStringLiteral("няма"));
  } else {
    const bool single =
        prescription->getMode() == Prescription::DispensingMode::Single;
    text += line(QStringLiteral("Рецепта"),
                 (single ? QStringLiteral("еднократна")
                         : QStringLiteral("многократна, %1 отпускания")
                               .arg(prescription->getDispensings())) +
                     QStringLiteral(", валидна до ") +
                     dateText(examination->getPrescriptionValidUntil()));
    QStringList medications;
    for (const Medication &medication : prescription->getMedications()) {
      medications.append(QStringLiteral("<li>%1, %2: %3</li>")
                             .arg(html(medication.getName()),
                                  html(medication.quantityText()),
                                  html(medication.dosageText())));
    }
    text += QStringLiteral("<ul>") + medications.join(QString()) +
            QStringLiteral("</ul>");
  }
  preview->setHtml(text);
}

void ExaminationsTab::cancelSelected() {
  const int row = selectedRow();
  if (row < 0) {
    return;
  }
  CancelSheetForm form(context, model->getExamination(row), this);
  if (form.exec() == QDialog::Accepted) {
    loadExaminations();
  }
}

} // namespace medoffice::gui
