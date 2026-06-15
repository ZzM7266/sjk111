/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

#include "sql/stmt/drop_index_stmt.h"
#include "common/log/log.h"
#include "storage/db/db.h"
#include "storage/table/table.h"

RC DropIndexStmt::create(Db *db, const DropIndexSqlNode &drop_index, Stmt *&stmt)
{
  const std::string &table_name  = drop_index.relation_name;
  const std::string &index_name  = drop_index.index_name;

  if (db == nullptr || table_name.empty() || index_name.empty()) {
    LOG_WARN("invalid parameter for drop index: db=%p, table=%s, index=%s",
             db, table_name.c_str(), index_name.c_str());
    return RC::INVALID_ARGUMENT;
  }

  Table *table = db->find_table(table_name.c_str());
  if (table == nullptr) {
    LOG_WARN("table %s not exist", table_name.c_str());
    return RC::SCHEMA_TABLE_NOT_EXIST;
  }

  stmt = new DropIndexStmt(table, index_name);
  return RC::SUCCESS;
}
