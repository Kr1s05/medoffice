#ifndef MEDOFFICE_DOCTORS_TAB_H
#define MEDOFFICE_DOCTORS_TAB_H
#include <libmedoffice/domain/doctor/Doctor.h>
#include <medoffice/AppContext.h>
#include <medoffice/models/DoctorTableModel.h>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QWidget>
namespace medoffice::gui {
class DoctorsTab : public QWidget {
  Q_OBJECT

public:
  explicit DoctorsTab(AppContext &context_arg, QWidget *parent = nullptr);

public slots:
  void reload();

private:
  AppContext &context;
  DoctorTableModel *model;
  QSortFilterProxyModel *proxy;
  QTableView *table;
  QGroupBox *details_box;
  QLabel *uin_label;
  QLabel *specialty_label;
  QLabel *duration_label;
  QLabel *phone_label;
  QLabel *address_label;
  QLabel *hours_label;
  QPushButton *new_button;
  QPushButton *edit_button;

  // nullptr if nothing selected, valid until the next reload
  const Doctor *selectedDoctor() const;
  void showDetails();
  void updateButtons();
  void newDoctor();
  void editDoctor();
};
} // namespace medoffice::gui
#endif
