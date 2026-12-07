#ifndef LIBMEDOFFICE_ICD_CATALOG_H
#define LIBMEDOFFICE_ICD_CATALOG_H
#include <libmedoffice/domain/Catalog.h>
namespace medoffice {
// МКБ-10 codes (НЗИС CL011)
class IcdCatalog : public Catalog {
public:
  // L DD, L DD.S or L DD.SS, e.g. "I10", "J06.9", "M54.50"
  bool isWellFormed(const QString &code) const override;
};
} // namespace medoffice
#endif
