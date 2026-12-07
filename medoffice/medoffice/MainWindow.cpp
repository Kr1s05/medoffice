#include <libmedoffice/tasks/IcdImportTask.h>
#include <libmedoffice/tasks/SpecialtyImportTask.h>
#include <medoffice/ErrorBox.h>
#include <medoffice/MainWindow.h>
#include <QCoreApplication>
#include <QMenuBar>
#include <QStatusBar>
#include <QTimer>
#include <memory>
namespace medoffice::gui {
namespace {

QString dataFile(const QString &name) {
  return QCoreApplication::applicationDirPath() + QStringLiteral("/data/") +
         name;
}

} // namespace

MainWindow::MainWindow(AppContext &context_arg, QWidget *parent)
    : QMainWindow(parent), context(context_arg), tabs(new QTabWidget(this)),
      patients_tab(new PatientsTab(context, this)),
      doctors_tab(new DoctorsTab(context, this)),
      schedule_tab(new ScheduleTab(context, this)),
      examinations_tab(new ExaminationsTab(context, this)),
      progress_bar(new QProgressBar(this)), import_task(0),
      specialty_import_task(0) {
  setWindowTitle(QStringLiteral("Медицински кабинет"));
  resize(1100, 700);

  QMenu *file_menu = menuBar()->addMenu(QStringLiteral("Файл"));
  file_menu->addAction(QStringLiteral("Изход"), this, &QWidget::close);

  tabs->addTab(patients_tab, QStringLiteral("Пациенти"));
  tabs->addTab(doctors_tab, QStringLiteral("Лекари"));
  tabs->addTab(schedule_tab, QStringLiteral("График"));
  tabs->addTab(examinations_tab, QStringLiteral("Прегледи"));
  setCentralWidget(tabs);
  connect(tabs, &QTabWidget::currentChanged, this,
          &MainWindow::reloadCurrentTab);

  progress_bar->setMaximumWidth(200);
  progress_bar->hide();
  statusBar()->addPermanentWidget(progress_bar);
  TaskManager *tasks = &context.getTaskManager();
  connect(tasks, &TaskManager::taskStarted, this,
          [this](quint64, const QString &name) {
            statusBar()->showMessage(name);
            progress_bar->setRange(0, 0);
            progress_bar->show();
          });
  connect(tasks, &TaskManager::taskProgress, this,
          &MainWindow::showTaskProgress);
  connect(tasks, &TaskManager::taskFinished, this, &MainWindow::taskFinished);
  connect(tasks, &TaskManager::taskFailed, this, &MainWindow::taskFailed);
  connect(patients_tab, &PatientsTab::statusMessage, statusBar(),
          [this](const QString &text) { statusBar()->showMessage(text); });

  reloadCurrentTab();
  QTimer::singleShot(0, this, &MainWindow::startImports);
}

void MainWindow::startImports() {
  try {
    if (context.getIcdCatalog().isEmpty()) {
      import_task = context.getTaskManager().start(
          std::make_unique<IcdImportTask>(context.getDbPath(),
                                          dataFile(QStringLiteral("CL011.tsv"))));
    } else {
      startSpecialtyImport();
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void MainWindow::startSpecialtyImport() {
  try {
    if (context.getSpecialtyCatalog().isEmpty()) {
      specialty_import_task = context.getTaskManager().start(
          std::make_unique<SpecialtyImportTask>(
              context.getDbPath(), dataFile(QStringLiteral("CL006.tsv"))));
    }
  } catch (const MedicalOfficeException &e) {
    showError(this, e);
  }
}

void MainWindow::showTaskProgress(quint64, qint64 done, qint64 total,
                                  const QString &message) {
  if (!message.isEmpty()) {
    statusBar()->showMessage(message);
  }
  progress_bar->setRange(0, static_cast<int>(total));
  progress_bar->setValue(static_cast<int>(done));
}

void MainWindow::taskFinished(quint64 id, const QVariant &result) {
  progress_bar->hide();
  if (id == import_task) {
    statusBar()->showMessage(
        QStringLiteral("МКБ-10: заредени %1 кода.").arg(result.toInt()));
    startSpecialtyImport();
  } else if (id == specialty_import_task) {
    statusBar()->showMessage(
        QStringLiteral("Специалности: заредени %1.").arg(result.toInt()));
  }
}

void MainWindow::taskFailed(quint64 id, const QString &message) {
  progress_bar->hide();
  statusBar()->clearMessage();
  if (id == import_task) {
    showError(this, QStringLiteral("Номенклатурата МКБ-10 не е заредена: ") +
                        message);
    startSpecialtyImport();
  } else if (id == specialty_import_task) {
    showError(this, QStringLiteral("Специалностите не са заредени: ") +
                        message);
  }
}

void MainWindow::reloadCurrentTab() {
  QWidget *current = tabs->currentWidget();
  if (current == patients_tab) {
    patients_tab->reload();
  } else if (current == doctors_tab) {
    doctors_tab->reload();
  } else if (current == schedule_tab) {
    schedule_tab->reload();
  } else if (current == examinations_tab) {
    examinations_tab->reload();
  }
}

} // namespace medoffice::gui
