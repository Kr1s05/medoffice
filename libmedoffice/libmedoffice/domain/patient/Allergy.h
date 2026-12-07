#ifndef LIBMEDOFFICE_ALLERGY_H
#define LIBMEDOFFICE_ALLERGY_H
#include <QString>
namespace medoffice {
// allergen required, reaction optional
class Allergy {
public:
  enum class Severity { Mild, Moderate, Severe };
  Allergy(const QString &allergen_arg, const QString &reaction_arg,
          Severity severity_arg)
      : allergen(validateAllergen(allergen_arg)),
        reaction(reaction_arg.trimmed()), severity(severity_arg) {}
  Allergy(const QString &allergen_arg, const QString &reaction_arg)
      : Allergy(allergen_arg, reaction_arg, Allergy::Severity::Moderate) {}
  const QString &getAllergen() const;
  const QString &getReaction() const;
  Severity getSeverity() const;

  void setAllergen(const QString &allergen_arg);
  void setReaction(const QString &reaction_arg);
  void setSeverity(Severity severity_arg);

private:
  static QString validateAllergen(const QString &allergen_arg);
  QString allergen, reaction;
  Severity severity;
};
} // namespace medoffice
#endif
