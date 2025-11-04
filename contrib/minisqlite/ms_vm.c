#include "ms_vm.h"

#include <stdio.h>

int ms_execute(MsDatabase *db, const MsStatement *stmt) {
    if (!db || !stmt) return 0;
    switch (stmt->type) {
        case MS_STMT_CREATE_TABLE:
            if (ms_db_create_table(db, &stmt->as.create_table)) {
                printf("[exec] created table '%s' with %zu columns\n",
                       stmt->as.create_table.name,
                       stmt->as.create_table.column_count);
                return 1;
            }
            return 0;
        case MS_STMT_INSERT:
            if (ms_db_insert_row(db, &stmt->as.insert)) {
                printf("[exec] inserted row into '%s'\n", stmt->as.insert.table_name);
                return 1;
            }
            return 0;
        case MS_STMT_SELECT: {
            MsTable *table = ms_db_find_table(db, stmt->as.select.table_name);
            if (!table) {
                fprintf(stderr, "[exec] no such table '%s'\n", stmt->as.select.table_name);
                return 0;
            }
            ms_db_dump_table(table);
            return 1;
        }
    }
    return 0;
}

