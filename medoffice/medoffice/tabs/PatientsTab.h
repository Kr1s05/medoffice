#ifndef MEDOFFICE_PATIENTS_TAB_H
#define MEDOFFICE_PATIENTS_TAB_H
#include <libmedoffice/domain/patient/Patient.h>
#include <medoffice/AppContext.h>
#include <medoffice/models/AppointmentListModel.h>
#include <medoffice/models/PatientTableModel.h>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QTimer>
#include <QWidget>
namespace medoffice::gui {
class PatientsTab : public QWidget {
  Q_OBJECT

public:
  explicit PatientsTab(AppContext &context_arg, QWidget *parent = nullptr);

public slots:
  void reload();

signals:
  void statusMessage(const QString &text);

private:
  AppContext &context;
  QLineEdit *search_edit;
  QTimer *search_timer;
  PatientTableModel *model;
  QSortFilterProxyModel *proxy;
  QTableView *table;
  QGroupBox *details_box;
  QLabel *egn_label;
  QLabel *birth_label;
  QLabel *sex_label;
  QLabel *phone_label;
  QLabel *address_label;
  QLabel *allergies_label;
  QLabel *conditions_label;
  AppointmentListModel *upcoming_model;
  QTableView *upcoming_table;
  QPushButton *cancel_button;
  QPushButton *move_button;
  QPushButton *edit_button;
  QPushButton *examine_button;
  QPushButton *pdf_button;
  // 0 if no export is running
  quint64 pdf_task;

  const Patient *selectedPatient() const;
  void showDetails();
  void showUpcoming(const Patient *patient);
  const Appointment *selectedUpcoming() const;
  void updateUpcomingButtons();
  void cancelUpcoming();
  void moveUpcoming();
  void newPatient();
  void editPatient();
  void newExamination();
  void exportPdf();
  void updateTaskButtons();
  void pdfFinished(quint64 id, const QVariant &result);
  void pdfFailed(quint64 id, const QString &message);
};
} // namespace medoffice::gui
#endif
