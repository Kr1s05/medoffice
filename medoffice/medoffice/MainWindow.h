#ifndef MEDOFFICE_MAIN_WINDOW_H
#define MEDOFFICE_MAIN_WINDOW_H
#include <medoffice/AppContext.h>
#include <medoffice/tabs/DoctorsTab.h>
#include <medoffice/tabs/ExaminationsTab.h>
#include <medoffice/tabs/PatientsTab.h>
#include <medoffice/tabs/ScheduleTab.h>
#include <QMainWindow>
#include <QProgressBar>
#include <QTabWidget>
namespace medoffice::gui {
class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(AppContext &context_arg, QWidget *parent = nullptr);

private:
  AppContext &context;
  QTabWidget *tabs;
  PatientsTab *patients_tab;
  DoctorsTab *doctors_tab;
  ScheduleTab *schedule_tab;
  ExaminationsTab *examinations_tab;
  QProgressBar *progress_bar;
  // 0 if the import wasn't started
  quint64 import_task;
  quint64 specialty_import_task;

  void startImports();
  void startSpecialtyImport();
  void showTaskProgress(quint64 id, qint64 done, qint64 total,
                        const QString &message);
  void taskFinished(quint64 id, const QVariant &result);
  void taskFailed(quint64 id, const QString &message);
  void reloadCurrentTab();
};
} // namespace medoffice::gui
#endif
