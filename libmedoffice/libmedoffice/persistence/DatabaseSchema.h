#ifndef LIBMEDOFFICE_DATABASE_SCHEMA_H
#define LIBMEDOFFICE_DATABASE_SCHEMA_H
#include <QSqlDatabase>
namespace medoffice {
// creates the tables that don't exist yet
void createSchema(const QSqlDatabase &db);
} // namespace medoffice
#endif
