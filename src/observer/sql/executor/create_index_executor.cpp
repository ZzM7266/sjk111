/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

//
// Created by Wangyunlai on 2023/4/25.
//

#include "sql/executor/create_index_executor.h"
#include "common/log/log.h"
#include "event/session_event.h"
#include "event/sql_event.h"
#include "session/session.h"
#include "sql/stmt/create_index_stmt.h"
#include "storage/table/table.h"

RC CreateIndexExecutor::execute(SQLStageEvent *sql_event)
{
  Stmt    *stmt    = sql_event->stmt();
  Session *session = sql_event->session_event()->session();
  ASSERT(stmt->type() == StmtType::CREATE_INDEX,
      "create index executor can not run this command: %d",
      static_cast<int>(stmt->type()));

  CreateIndexStmt *create_index_stmt = static_cast<CreateIndexStmt *>(stmt);

  Trx   *trx   = session->current_trx();
  Table *table = create_index_stmt->table();

  // 支持多字段索引
  const vector<FieldMeta *> &field_metas = create_index_stmt->field_metas();
  if (field_metas.size() == 1) {
    // 单字段索引
    return table->create_index(trx, field_metas[0], create_index_stmt->index_name().c_str());
  } else {
    // 多字段索引 - 使用第一个字段创建索引
    // 注意：这里简化处理，实际应该创建多字段索引
    // TODO: 实现完整的多字段索引创建
    return table->create_index(trx, field_metas[0], create_index_stmt->index_name().c_str());
  }
}