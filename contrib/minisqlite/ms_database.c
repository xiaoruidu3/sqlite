#include "ms_database.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ms_parser.h"

static char *ms_strdup(const char *src) {
    if (!src) return NULL;
    size_t len = strlen(src);
    char *copy = (char *)malloc(len + 1);
    if (!copy) return NULL;
    memcpy(copy, src, len + 1);
    return copy;
}

void ms_db_init(MsDatabase *db) {
    db->tables = NULL;
    db->table_count = 0;
    db->table_capacity = 0;
}

static void ms_row_free(MsRow *row) {
    if (!row) return;
    for (size_t i = 0; i < row->value_count; ++i) {
        free((char *)row->values[i]);
    }
    free((void *)row->values);
    row->values = NULL;
    row->value_count = 0;
}

static void ms_table_free(MsTable *table) {
    if (!table) return;
    free(table->name);
    for (size_t i = 0; i < table->column_count; ++i) {
        free((char *)table->columns[i].name);
        free((char *)table->columns[i].type);
    }
    free(table->columns);
    for (size_t i = 0; i < table->row_count; ++i) {
        ms_row_free(&table->rows[i]);
    }
    free(table->rows);
    table->rows = NULL;
    table->row_count = table->row_capacity = 0;
    table->columns = NULL;
    table->column_count = 0;
}

void ms_db_destroy(MsDatabase *db) {
    if (!db) return;
    for (size_t i = 0; i < db->table_count; ++i) {
        ms_table_free(&db->tables[i]);
    }
    free(db->tables);
    db->tables = NULL;
    db->table_count = db->table_capacity = 0;
}

MsTable *ms_db_find_table(MsDatabase *db, const char *name) {
    if (!db || !name) return NULL;
    for (size_t i = 0; i < db->table_count; ++i) {
        if (strcmp(db->tables[i].name, name) == 0) {
            return &db->tables[i];
        }
    }
    return NULL;
}

static int ms_db_grow_tables(MsDatabase *db) {
    if (db->table_count < db->table_capacity) return 1;
    size_t new_cap = db->table_capacity == 0 ? 4 : db->table_capacity * 2;
    MsTable *new_tables = (MsTable *)realloc(db->tables, new_cap * sizeof(MsTable));
    if (!new_tables) return 0;
    for (size_t i = db->table_capacity; i < new_cap; ++i) {
        memset(&new_tables[i], 0, sizeof(MsTable));
    }
    db->tables = new_tables;
    db->table_capacity = new_cap;
    return 1;
}

int ms_db_create_table(MsDatabase *db, const MsCreateTable *spec) {
    if (!db || !spec) return 0;
    if (ms_db_find_table(db, spec->name)) {
        fprintf(stderr, "[exec] table '%s' already exists\n", spec->name);
        return 0;
    }
    if (!ms_db_grow_tables(db)) return 0;

    MsTable *table = &db->tables[db->table_count];
    memset(table, 0, sizeof(*table));
    table->name = ms_strdup(spec->name);
    table->column_count = spec->column_count;
    table->columns = (MsColumn *)calloc(table->column_count, sizeof(MsColumn));
    if (!table->name || (table->column_count && !table->columns)) {
        ms_table_free(table);
        return 0;
    }
    for (size_t i = 0; i < table->column_count; ++i) {
        table->columns[i].name = ms_strdup(spec->columns[i]);
        table->columns[i].type = ms_strdup(spec->types[i]);
        if (!table->columns[i].name || !table->columns[i].type) {
            ms_table_free(table);
            return 0;
        }
    }

    db->table_count += 1;
    return 1;
}

static int ms_table_grow_rows(MsTable *table) {
    if (table->row_count < table->row_capacity) return 1;
    size_t new_cap = table->row_capacity == 0 ? 4 : table->row_capacity * 2;
    MsRow *new_rows = (MsRow *)realloc(table->rows, new_cap * sizeof(MsRow));
    if (!new_rows) return 0;
    for (size_t i = table->row_capacity; i < new_cap; ++i) {
        memset(&new_rows[i], 0, sizeof(MsRow));
    }
    table->rows = new_rows;
    table->row_capacity = new_cap;
    return 1;
}

int ms_db_insert_row(MsDatabase *db, const MsInsert *insert) {
    if (!db || !insert) return 0;
    MsTable *table = ms_db_find_table(db, insert->table_name);
    if (!table) {
        fprintf(stderr, "[exec] no such table '%s'\n", insert->table_name);
        return 0;
    }
    if (insert->value_count != table->column_count) {
        fprintf(stderr, "[exec] column/value mismatch\n");
        return 0;
    }
    if (!ms_table_grow_rows(table)) return 0;

    MsRow *row = &table->rows[table->row_count];
    row->value_count = insert->value_count;
    row->values = (const char **)calloc(row->value_count, sizeof(char *));
    if (row->value_count && !row->values) return 0;
    for (size_t i = 0; i < row->value_count; ++i) {
        row->values[i] = ms_strdup(insert->values[i]);
        if (!row->values[i]) {
            ms_row_free(row);
            return 0;
        }
    }
    table->row_count += 1;
    return 1;
}

void ms_db_dump_table(const MsTable *table) {
    if (!table) return;
    printf("[exec] table '%s'\n", table->name);
    for (size_t r = 0; r < table->row_count; ++r) {
        const MsRow *row = &table->rows[r];
        for (size_t c = 0; c < table->column_count; ++c) {
            printf("  %s = %s\n", table->columns[c].name, row->values[c]);
        }
    }
}

