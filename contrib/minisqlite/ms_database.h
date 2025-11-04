#ifndef MS_DATABASE_H
#define MS_DATABASE_H

#include <stddef.h>

#include "ms_parser.h"

typedef struct {
    const char *name;
    const char *type;
} MsColumn;

typedef struct {
    const char **values;
    size_t value_count;
} MsRow;

typedef struct {
    char *name;
    MsColumn *columns;
    size_t column_count;
    MsRow *rows;
    size_t row_count;
    size_t row_capacity;
} MsTable;

typedef struct {
    MsTable *tables;
    size_t table_count;
    size_t table_capacity;
} MsDatabase;

void ms_db_init(MsDatabase *db);
void ms_db_destroy(MsDatabase *db);
MsTable *ms_db_find_table(MsDatabase *db, const char *name);
int ms_db_create_table(MsDatabase *db, const MsCreateTable *spec);
int ms_db_insert_row(MsDatabase *db, const MsInsert *insert);
void ms_db_dump_table(const MsTable *table);

#endif /* MS_DATABASE_H */
