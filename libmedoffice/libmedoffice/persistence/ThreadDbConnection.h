#ifndef LIBMEDOFFICE_THREAD_DB_CONNECTION_H
#define LIBMEDOFFICE_THREAD_DB_CONNECTION_H
#include <QSqlDatabase>
#include <QString>
namespace medoffice {
// one SQLite connection for the current thread
class ThreadDbConnection {
public:
  // creates the file if it's missing
  explicit ThreadDbConnection(const QString &path_arg);
  ThreadDbConnection(const ThreadDbConnection &) = delete;
  ThreadDbConnection &operator=(const ThreadDbConnection &) = delete;
  ~ThreadDbConnection();

  QSqlDatabase database() const;

private:
  QString connection_name;
  static QString nextConnectionName();
  static void close(const QString &name);
};
} // namespace medoffice
#endif
