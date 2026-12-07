#ifndef LIBMEDOFFICE_RECORD_ID_H
#define LIBMEDOFFICE_RECORD_ID_H
#include <QtGlobal>
#include <libmedoffice/exceptions/ValidationException.h>
namespace medoffice {
// new objects have id 0, the db hands out ids from 1
inline qint64 validateRecordId(qint64 id) {
  if (id <= 0) {
    throw ValidationException(
        QStringLiteral("Невалиден идентификатор на запис."),
        QString::number(id));
  }
  return id;
}
} // namespace medoffice
#endif
