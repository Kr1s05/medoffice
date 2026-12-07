#ifndef LIBMEDOFFICE_SEARCH_TEXT_H
#define LIBMEDOFFICE_SEARCH_TEXT_H
#include <QRegularExpression>
#include <QString>
#include <QStringList>
namespace medoffice {

// sqlite LIKE and instr isnt case insensitive for BG so text is stored lowered

inline QStringList searchWords(const QString &text) {
  static const QRegularExpression separators(QStringLiteral("[\\s-]+"));
  return text.toLower().split(separators, Qt::SkipEmptyParts);
}

inline QString searchNames(const QString &first_name,
                           const QString &middle_name,
                           const QString &last_name) {
  const QStringList words =
      searchWords(first_name + QLatin1Char(' ') + middle_name +
                  QLatin1Char(' ') + last_name);
  return words.isEmpty() ? QString()
                         : QLatin1Char(' ') + words.join(QLatin1Char(' '));
}

} // namespace medoffice
#endif
