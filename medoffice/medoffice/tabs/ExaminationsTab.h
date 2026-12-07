#ifndef MEDOFFICE_EXAMINATIONS_TAB_H
#define MEDOFFICE_EXAMINATIONS_TAB_H
#include <medoffice/AppContext.h>
#include <medoffice/models/ExaminationTableModel.h>
#include <medoffice/widgets/PatientPicker.h>
#include <QComboBox>
#include <QDateEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QTextBrowser>
#include <QWidget>
namespace medoffice::gui {
class ExaminationsTab : public QWidget {
  Q_OBJECT

public:
  explicit ExaminationsTab(AppContext &context_arg, QWidget *parent = nullptr);

public slots:
  void reload();

private:
  AppContext &context;
  PatientPicker *patient_picker;
  QComboBox *doctor_combo;
  QDateEdit *from_edit;
  QDateEdit *to_edit;
  ExaminationTableModel *model;
  QSortFilterProxyModel *proxy;
  QTableView *table;
  QTextBrowser *preview;
  QPushButton *cancel_button;

  void loadExaminations();
  // -1 if nothing selected
  int selectedRow() const;
  void showPreview();
  void cancelSelected();
};
} // namespace medoffice::gui
#endif
