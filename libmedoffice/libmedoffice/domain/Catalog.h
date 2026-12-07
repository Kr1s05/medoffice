#ifndef LIBMEDOFFICE_CATALOG_H
#define LIBMEDOFFICE_CATALOG_H
#include <libmedoffice/exceptions/ValidationException.h>
#include <QList>
#include <QString>
namespace medoffice {
class Catalog {
public:
  class CodeEntry {
  public:
    QString code, description;
  };
  virtual ~Catalog() = default;
  void verify(const QString &code) const {
    if (!isWellFormed(code)) {
      throw ValidationException(QStringLiteral("Кодът е в невалиден формат."), code);
    } else if (!contains(code)) {
      throw ValidationException(QStringLiteral("Кодът не съществува в номенклатурата."), code);
    }
  }
  virtual bool contains(const QString &code) const = 0;
  virtual bool isWellFormed(const QString &code) const = 0;
  virtual QString getDescription(const QString &code) const = 0;
  virtual QList<CodeEntry> search(const QString &text, int limit) const = 0;
};
} // namespace medoffice
#endif
