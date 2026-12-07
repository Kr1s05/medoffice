#include <libmedoffice/domain/examination/IcdCatalog.h>
#include <QRegularExpression>
namespace medoffice {

bool IcdCatalog::isWellFormed(const QString &code) const {
  static const QRegularExpression format(QRegularExpression::anchoredPattern(
      QStringLiteral("[A-Z][0-9]{2}(\\.[0-9]{1,2})?")));
  return format.match(code).hasMatch();
}

} // namespace medoffice
