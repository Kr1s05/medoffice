#ifndef LIBMEDOFFICE_SPECIALTY_CATALOG_H
#define LIBMEDOFFICE_SPECIALTY_CATALOG_H
#include <libmedoffice/domain/Catalog.h>
namespace medoffice {
// НЗИС CL006 specialties
class SpecialtyCatalog : public Catalog {
public:
  // exactly 4 digits, e.g. "1020"
  bool isWellFormed(const QString &code) const override;
};
} // namespace medoffice
#endif
