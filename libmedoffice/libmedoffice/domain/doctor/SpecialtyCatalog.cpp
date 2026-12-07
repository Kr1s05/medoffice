#include <libmedoffice/domain/doctor/SpecialtyCatalog.h>
#include <algorithm>
namespace medoffice {

bool SpecialtyCatalog::isWellFormed(const QString &code) const {
  return code.size() == 4 &&
         std::all_of(code.cbegin(), code.cend(),
                     [](QChar c) { return c.isDigit(); });
}

} // namespace medoffice
