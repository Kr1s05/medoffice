#include <QFile>
#include <QTextStream>
#include <libmedoffice/details/Tsv.h>
#include <libmedoffice/exceptions/TaskException.h>
namespace medoffice {

QList<QStringList> readTsv(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    throw TaskException(
        QStringLiteral("Файлът с номенклатурата не може да бъде прочетен."),
        path + QStringLiteral(": ") + file.errorString());
  }
  QTextStream in(&file);
  QList<QStringList> rows;
  while (!in.atEnd()) {
    rows.append(in.readLine().split(QLatin1Char('\t')));
  }
  return rows;
}

qsizetype findHeaderRow(const QList<QStringList> &rows,
                        const QStringList &headers) {
  for (qsizetype i = 0; i < rows.size(); ++i) {
    bool all = true;
    for (const QString &header : headers) {
      all = all && rows.at(i).contains(header);
    }
    if (all) {
      return i;
    }
  }
  return -1;
}

QString tsvCell(const QStringList &row, qsizetype column) {
  return column < row.size() ? row.at(column).trimmed() : QString();
}

} // namespace medoffice
