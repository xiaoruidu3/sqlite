#ifndef MS_VM_H
#define MS_VM_H

#include "ms_parser.h"
#include "ms_database.h"

int ms_execute(MsDatabase *db, const MsStatement *stmt);

#endif /* MS_VM_H */
