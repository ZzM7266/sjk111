/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

#include "observer/sql/stmt/create_index_stmt.h"
#include "common/log/log.h"
#include "observer/storage/db/db.h"
#include "observer/storage/table/table.h"

// 仅保留一个create方法（无重复定义）
RC CreateIndexStmt::create(Db *db, const CreateIndexSqlNode &create_index, Stmt *&stmt)
{
  // 1. 匹配CreateIndexSqlNode真实成员名（无拼写错误）
  const std::string &table_name       = create_index.relation_name;   // 表名：relation_name
  const vector<string> &attribute_names = create_index.attribute_names; // 字段名列表：attribute_names
  const std::string &index_name       = create_index.index_name;     // 索引名：index_name

  // 2. 前置校验（无空值，日志输出完整）
  if (db == nullptr || table_name.empty() || attribute_names.empty() || index_name.empty()) {
    LOG_WARN("invalid parameter for create index: db=%p, table=%s, fields=%zu, index=%s",
             db, table_name.c_str(), attribute_names.size(), index_name.c_str());
    return RC::INVALID_ARGUMENT;
  }

  // 3. 查找表（无笔误，table_name变量复用）
  Table *table = db->find_table(table_name.c_str());
  if (table == nullptr) {
    LOG_WARN("table %s not exist", table_name.c_str());
    return RC::SCHEMA_TABLE_NOT_EXIST;
  }

  // 4. 查找所有字段
  vector<FieldMeta *> field_metas;
  for (const auto &field_name : attribute_names) {
    const FieldMeta *field_meta = table->table_meta().field(field_name.c_str());
    if (field_meta == nullptr) {
      LOG_WARN("field %s not exist in table %s", field_name.c_str(), table_name.c_str());
      return RC::SCHEMA_FIELD_NOT_EXIST;
    }
    field_metas.push_back(const_cast<FieldMeta *>(field_meta));
  }

  // 5. 构造对象（支持多字段）
  stmt = new CreateIndexStmt(table, field_metas, index_name);
  return RC::SUCCESS;
}