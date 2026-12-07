#ifndef LIBMEDOFFICE_MEDICATION_H
#define LIBMEDOFFICE_MEDICATION_H
#include <QString>
namespace medoffice {
// one drug on a prescription
class Medication {
public:
  // quantity is in packs, the note is optional
  Medication(const QString &name_arg, int quantity_arg,
             const QString &dose_arg, const QString &frequency_arg,
             const QString &duration_arg, const QString &note_arg);
  // no note
  Medication(const QString &name_arg, int quantity_arg,
             const QString &dose_arg, const QString &frequency_arg,
             const QString &duration_arg);

  const QString &getName() const;
  int getQuantity() const;
  const QString &getDose() const;
  const QString &getFrequency() const;
  const QString &getDuration() const;
  const QString &getNote() const;

  // "1 опаковка" or "2 опаковки"
  QString quantityText() const;
  // the note goes on its own line
  QString dosageText() const;

private:
  QString name;
  int quantity;
  QString dose;
  QString frequency;
  QString duration;
  QString note;
  static QString validateRequired(const QString &text, const QString &field);
  static int validateQuantity(int quantity_arg);
};
} // namespace medoffice
#endif
