#ifndef LIBMEDOFFICE_TSV_H
#define LIBMEDOFFICE_TSV_H
#include <QList>
#include <QString>
#include <QStringList>
namespace medoffice {

QList<QStringList> readTsv(const QString &path);

// find first row that contains every text of headers; -1 if none.
qsizetype findHeaderRow(const QList<QStringList> &rows,
                        const QStringList &headers);

QString tsvCell(const QStringList &row, qsizetype column);

} // namespace medoffice
#endif
