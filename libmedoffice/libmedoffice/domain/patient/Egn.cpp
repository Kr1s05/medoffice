#include <libmedoffice/domain/patient/Egn.h>
#include <libmedoffice/exceptions/ValidationException.h>

#include <algorithm>
#include <array>

namespace medoffice {
namespace {

constexpr int egn_length = 10;
constexpr std::array<int, 9> weights = {2, 4, 8, 5, 10, 9, 7, 3, 6};

// only call after the digit check
int digitAt(const QString &egn, int i) { return egn.at(i).digitValue(); }

int twoDigitsAt(const QString &egn, int i) {
  return digitAt(egn, i) * 10 + digitAt(egn, i + 1);
}

// decodes YYMMDD; invalid QDate if wrong
QDate decodeBirthDate(const QString &egn) {
  int year = twoDigitsAt(egn, 0);
  int month = twoDigitsAt(egn, 2);
  const int day = twoDigitsAt(egn, 4);

  if (month >= 1 && month <= 12) {
    year += 1900;
  } else if (month >= 21 && month <= 32) {
    year += 1800;
    month -= 20;
  } else if (month >= 41 && month <= 52) {
    year += 2000;
    month -= 40;
  } else {
    return QDate();
  }
  return QDate(year, month, day); // invalid for e.g. 31 April or 29 Feb 2023
}

int checksum(const QString &egn) {
  int sum = 0;
  for (int i = 0; i < 9; ++i) {
    sum += digitAt(egn, i) * weights[i];
  }
  const int remainder = sum % 11;
  return remainder == 10 ? 0 : remainder;
}

} // namespace

void Egn::validate(const QString &egn_arg) {
  if (egn_arg.size() != egn_length) {
    throw ValidationException(QStringLiteral("ЕГН трябва да съдържа точно 10 цифри."));
  }
  if (!std::all_of(egn_arg.cbegin(), egn_arg.cend(),
                   [](QChar c) { return c.isDigit(); })) {
    throw ValidationException(QStringLiteral("ЕГН може да съдържа само цифри."));
  }
  const QDate decoded = decodeBirthDate(egn_arg);
  if (!decoded.isValid()) {
    throw ValidationException(QStringLiteral("ЕГН съдържа невалидна дата на раждане."));
  }
  if (decoded > QDate::currentDate()) {
    throw ValidationException(QStringLiteral("ЕГН съдържа бъдеща дата на раждане."));
  }
  if (checksum(egn_arg) != digitAt(egn_arg, 9)) {
    throw ValidationException(QStringLiteral("Контролната цифра на ЕГН не съвпада."));
  }
}
const QString &Egn::getEgn() const { return egn; }

QDate Egn::getBirthDate() const { return decodeBirthDate(egn); }

Sex Egn::getSex() const {
  return digitAt(egn, 8) % 2 == 0 ? Sex::Male : Sex::Female;
}

} // namespace medoffice
