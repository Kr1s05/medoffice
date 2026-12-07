#include <libmedoffice/exceptions/PersistenceException.h>
#include <libmedoffice/persistence/DatabaseSchema.h>
#include <libmedoffice/persistence/ThreadDbConnection.h>
#include <medoffice/AppContext.h>
#include <medoffice/MainWindow.h>
#include <QApplication>
#include <QDir>
#include <QLocale>
#include <QMessageBox>
#include <QStandardPaths>

using namespace medoffice;

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);
  QApplication::setOrganizationName(QStringLiteral("medoffice"));
  QApplication::setApplicationName(QStringLiteral("medoffice"));
  QApplication::setStyle(QStringLiteral("Fusion"));
  QLocale::setDefault(QLocale(QLocale::Bulgarian, QLocale::Bulgaria));

  const QString folder =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(folder);
  const QString db_path = folder + QStringLiteral("/medoffice.sqlite");
  try {
    ThreadDbConnection connection(db_path);
    createSchema(connection.database());
    gui::AppContext context(db_path, connection.database());
    gui::MainWindow window(context);
    window.show();
    return app.exec();
  } catch (const PersistenceException &e) {
    QMessageBox::critical(nullptr, QStringLiteral("Грешка"), e.getMessage());
    return 1;
  }
}
