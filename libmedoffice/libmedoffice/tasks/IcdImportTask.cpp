#include <libmedoffice/details/Tsv.h>
#include <libmedoffice/exceptions/TaskException.h>
#include <libmedoffice/persistence/SqlIcdCatalog.h>
#include <libmedoffice/persistence/ThreadDbConnection.h>
#include <libmedoffice/tasks/IcdImportTask.h>
namespace medoffice {
namespace {

const QString code_header = QStringLiteral("Key");
const QString name_header = QStringLiteral("Description BG");
const QString unknown_format =
    QStringLiteral("Номенклатурата е в непознат формат.");
// read the file, then write the codes
constexpr int step_count = 2;

QList<Catalog::CodeEntry> readEntries(const QList<QStringList> &rows) {
  const qsizetype header = findHeaderRow(rows, {code_header, name_header});
  if (header < 0) {
    throw TaskException(unknown_format,
                        QStringLiteral("Липсват колони ") + code_header +
                            QStringLiteral(" и ") + name_header);
  }
  const qsizetype code_column = rows.at(header).indexOf(code_header);
  const qsizetype name_column = rows.at(header).indexOf(name_header);

  QList<Catalog::CodeEntry> entries;
  for (qsizetype i = header + 1; i < rows.size(); ++i) {
    const QString code = tsvCell(rows.at(i), code_column);
    const QString name = tsvCell(rows.at(i), name_column);
    if (code.isEmpty() && name.isEmpty()) {
      continue;
    }
    if (code.isEmpty()) {
      throw TaskException(unknown_format,
                          QStringLiteral("Наименование без код: ") + name);
    }
    if (name.isEmpty()) {
      throw TaskException(unknown_format,
                          QStringLiteral("Код без наименование: ") + code);
    }
    entries.append({code, name});
  }
  if (entries.isEmpty()) {
    throw TaskException(unknown_format, QStringLiteral("Няма кодове."));
  }
  return entries;
}

} // namespace

IcdImportTask::IcdImportTask(const QString &db_path_arg,
                             const QString &tsv_path_arg)
    : db_path(db_path_arg), tsv_path(tsv_path_arg) {}

QString IcdImportTask::name() const {
  return QStringLiteral("Импорт на МКБ-10");
}

QString IcdImportTask::signature() const { return fixedSignature(); }

QString IcdImportTask::fixedSignature() {
  return QStringLiteral("icd-import");
}

QVariant IcdImportTask::run(ProgressReporter &reporter) {
  reporter.report(0, step_count, QStringLiteral("Четене на номенклатурата."));
  const QList<Catalog::CodeEntry> entries = readEntries(readTsv(tsv_path));

  reporter.report(1, step_count, QStringLiteral("Запис на кодовете."));
  const ThreadDbConnection connection(db_path);
  SqlIcdCatalog(connection.database()).replaceAll(entries);

  reporter.report(step_count, step_count, QStringLiteral("Импортът завърши."));
  return static_cast<int>(entries.size());
}

} // namespace medoffice
