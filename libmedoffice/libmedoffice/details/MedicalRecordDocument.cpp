#include <QStringList>
#include <libmedoffice/details/MedicalRecordDocument.h>
namespace medoffice {
namespace {

const QString dash = QStringLiteral("—");
const QString date_format = QStringLiteral("dd.MM.yyyy");
const QString date_time_format = QStringLiteral("dd.MM.yyyy HH:mm");
const QString table_start = QStringLiteral(
    "<table width=\"100%\" border=\"1\" cellspacing=\"0\" cellpadding=\"4\">");

QString text(const QString &value) {
  if (value.trimmed().isEmpty()) {
    return dash;
  }
  return value.toHtmlEscaped().replace(QLatin1Char('\n'),
                                       QStringLiteral("<br>"));
}

QString date(const QDate &value) {
  return value.isValid() ? value.toString(date_format) : dash;
}

QString dateTime(const QDateTime &value) {
  return value.isValid() ? value.toString(date_time_format) : dash;
}

// Allergies are printed in bold red.
QString alert(const QString &html) {
  return QStringLiteral("<span style=\"color:#b00000; font-weight:bold\">") +
         html + QStringLiteral("</span>");
}

QString row(const QStringList &cells, bool header = false) {
  const QString tag = header ? QStringLiteral("th") : QStringLiteral("td");
  QString html = QStringLiteral("<tr>");
  for (const QString &cell : cells) {
    html += QLatin1Char('<') + tag + QLatin1Char('>') + cell +
            QStringLiteral("</") + tag + QLatin1Char('>');
  }
  return html + QStringLiteral("</tr>");
}

QString heading(const QString &tag, const QString &title) {
  return QLatin1Char('<') + tag + QLatin1Char('>') + title +
         QStringLiteral("</") + tag + QLatin1Char('>');
}

QString paragraph(const QString &html) {
  return QStringLiteral("<p>") + html + QStringLiteral("</p>");
}

QString sexText(Sex sex) {
  return sex == Sex::Male ? QStringLiteral("мъж") : QStringLiteral("жена");
}

QString severityText(Allergy::Severity severity) {
  switch (severity) {
  case Allergy::Severity::Mild:
    return QStringLiteral("лека");
  case Allergy::Severity::Moderate:
    return QStringLiteral("умерена");
  case Allergy::Severity::Severe:
    return QStringLiteral("тежка");
  }
  return dash;
}

QString diagnosisText(const Diagnosis &diagnosis) {
  return text(diagnosis.getCode()) + QStringLiteral(" — ") +
         text(diagnosis.getName());
}

QString prescriptionHtml(const MedicalExamination &examination) {
  const std::optional<Prescription> &prescription =
      examination.getPrescription();
  if (!prescription) {
    return paragraph(QStringLiteral("Не е издадена рецепта."));
  }
  const QString mode =
      prescription->getMode() == Prescription::DispensingMode::Single
          ? QStringLiteral("еднократно")
          : QStringLiteral("многократно, %1 пъти")
                .arg(prescription->getDispensings());
  QString html =
      paragraph(QStringLiteral("Бланка: бяла рецепта<br>Отпускане: ") + mode +
                QStringLiteral("<br>Валидна до: ") +
                date(examination.getPrescriptionValidUntil()));
  html += table_start +
          row({QStringLiteral("Лекарство"), QStringLiteral("Количество"),
               QStringLiteral("Начин на прием")},
              true);
  for (const Medication &medication : prescription->getMedications()) {
    html += row({text(medication.getName()), text(medication.quantityText()),
                 text(medication.dosageText())});
  }
  return html + QStringLiteral("</table>");
}

} // namespace

MedicalRecordDocument::MedicalRecordDocument(
    const Patient &patient_arg,
    const QList<MedicalExamination> &examinations_arg,
    const QHash<qint64, Doctor> &doctors_arg, const QDateTime &generated_at_arg)
    : patient(patient_arg), examinations(examinations_arg),
      doctors(doctors_arg), generated_at(generated_at_arg) {}

QString MedicalRecordDocument::toHtml() const {
  QString html = QStringLiteral("<html><body>") + summaryHtml();
  for (const MedicalExamination &examination : examinations) {
    html += examinationHtml(examination);
  }
  return html + QStringLiteral("</body></html>");
}

QString MedicalRecordDocument::summaryHtml() const {
  QString html =
      heading(QStringLiteral("h1"), QStringLiteral("Медицинско досие")) +
      paragraph(QStringLiteral("Изготвено на ") + dateTime(generated_at));

  html +=
      heading(QStringLiteral("h2"), QStringLiteral("Пациент")) + table_start +
      row({QStringLiteral("Име"), text(patient.getFullName())}) +
      row({QStringLiteral("ЕГН"), text(patient.identifier())}) +
      row({QStringLiteral("Дата на раждане"), date(patient.getBirthDate())}) +
      row({QStringLiteral("Пол"), sexText(patient.getSex())}) +
      row({QStringLiteral("Възраст"),
           QStringLiteral("%1 г.").arg(
               patient.getAgeOnDate(generated_at.date()))}) +
      row({QStringLiteral("Адрес"), text(patient.getAddress())}) +
      row({QStringLiteral("Телефон"), text(patient.getPhone())}) +
      QStringLiteral("</table>");

  html += heading(QStringLiteral("h2"), QStringLiteral("Алергии"));
  if (patient.getAllergies().isEmpty()) {
    html += paragraph(QStringLiteral("Няма въведени алергии."));
  } else {
    html +=
        table_start + row({QStringLiteral("Алерген"), QStringLiteral("Реакция"),
                           QStringLiteral("Тежест")},
                          true);
    for (const Allergy &allergy : patient.getAllergies()) {
      html += row({alert(text(allergy.getAllergen())),
                   alert(text(allergy.getReaction())),
                   alert(severityText(allergy.getSeverity()))});
    }
    html += QStringLiteral("</table>");
  }

  html += heading(QStringLiteral("h2"), QStringLiteral("Заболявания"));
  if (patient.getConditions().isEmpty()) {
    html += paragraph(QStringLiteral("Няма въведени заболявания."));
  } else {
    html += table_start +
            row({QStringLiteral("Заболяване"), QStringLiteral("От")}, true);
    for (const Condition &condition : patient.getConditions()) {
      html += row(
          {text(condition.getDescription()), date(condition.getStartDate())});
    }
    html += QStringLiteral("</table>");
  }

  html += heading(QStringLiteral("h2"), QStringLiteral("Амбулаторни листове"));
  if (examinations.isEmpty()) {
    return html +
           paragraph(QStringLiteral("Няма издадени амбулаторни листове."));
  }
  html +=
      table_start + row({QStringLiteral("№"), QStringLiteral("Дата"),
                         QStringLiteral("Лекар"), QStringLiteral("Диагноза")},
                        true);
  for (const MedicalExamination &examination : examinations) {
    html += row({QString::number(examination.getNumber()),
                 date(examination.getExaminedAt().date()),
                 doctorText(examination.getDoctorId()),
                 diagnosisText(examination.getDiagnosis())});
  }
  return html + QStringLiteral("</table>");
}

QString MedicalRecordDocument::examinationHtml(
    const MedicalExamination &examination) const {
  QString html = QStringLiteral("<h2 style=\"page-break-before: always\">"
                                "Амбулаторен лист № %1</h2>")
                     .arg(examination.getNumber());
  html += paragraph(
      QStringLiteral("Дата и час на прегледа: ") +
      dateTime(examination.getExaminedAt()) +
      QStringLiteral("<br>Въведен на: ") +
      dateTime(examination.getEnteredAt()) + QStringLiteral("<br>Посещение: ") +
      (examination.isWalkIn() ? QStringLiteral("без записан час")
                              : QStringLiteral("по записан час")));
  html += heading(QStringLiteral("h3"), QStringLiteral("Лекар")) +
          paragraph(doctorText(examination.getDoctorId()));
  html += heading(QStringLiteral("h3"), QStringLiteral("Оплаквания")) +
          paragraph(text(examination.getSymptoms()));
  html += heading(QStringLiteral("h3"), QStringLiteral("Анамнеза")) +
          paragraph(text(examination.getAnamnesis()));
  html += heading(QStringLiteral("h3"), QStringLiteral("Обективно състояние")) +
          paragraph(text(examination.getObjectiveStatus()));
  html += heading(QStringLiteral("h3"), QStringLiteral("Основна диагноза")) +
          paragraph(diagnosisText(examination.getDiagnosis()));
  html += heading(QStringLiteral("h3"), QStringLiteral("Терапия")) +
          paragraph(text(examination.getTreatment()));
  html += heading(QStringLiteral("h3"), QStringLiteral("Рецепта")) +
          prescriptionHtml(examination);
  return html;
}

QString MedicalRecordDocument::doctorText(qint64 doctor_id) const {
  const auto it = doctors.constFind(doctor_id);
  if (it == doctors.cend()) {
    return dash;
  }
  return text(it->describe());
}

} // namespace medoffice
