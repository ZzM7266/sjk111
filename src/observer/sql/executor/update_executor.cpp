/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "sql/executor/update_executor.h"
#include "common/log/log.h"
#include "sql/stmt/update_stmt.h"
#include "sql/stmt/filter_stmt.h"
#include "event/sql_event.h"
#include "event/session_event.h"
#include "session/session.h"
#include "storage/db/db.h"
#include "storage/table/table.h"
#include "storage/record/record.h"
#include "storage/record/record_scanner.h"
#include "storage/field/field.h"
#include <string.h>

RC UpdateExecutor::execute(SQLStageEvent *sql_event)
{
  Stmt *stmt = sql_event->stmt();
  UpdateStmt *update_stmt = static_cast<UpdateStmt *>(stmt);

  Table *table = update_stmt->table();
  const FieldMeta *field_meta = update_stmt->field_meta();
  const Value &new_value = update_stmt->value();
  FilterStmt *filter_stmt = update_stmt->filter_stmt();

  LOG_INFO("UPDATE: table=%s, field=%s, has_filter=%d",
      table->name(), field_meta->name(), filter_stmt != nullptr ? 1 : 0);

  SessionEvent *session_event = sql_event->session_event();
  Trx *trx = session_event->session()->current_trx();
  LOG_INFO("UPDATE: trx=%p", trx);

  RecordScanner *scanner = nullptr;
  RC rc = table->get_record_scanner(scanner, trx, ReadWriteMode::READ_WRITE);
  if (rc != RC::SUCCESS) {
    LOG_WARN("UPDATE: failed to get record scanner. rc=%d", rc);
    return rc;
  }
  LOG_INFO("UPDATE: scanner obtained");

  rc = scanner->open_scan();
  if (rc != RC::SUCCESS) {
    LOG_WARN("UPDATE: failed to open scanner. rc=%d", rc);
    delete scanner;
    return rc;
  }
  LOG_INFO("UPDATE: scanner opened");

  Record current_record;
  int updated_count = 0;

  while (true) {
    rc = scanner->next(current_record);
    if (rc == RC::RECORD_EOF) {
      LOG_INFO("UPDATE: end of records reached");
      break;
    }
    if (rc != RC::SUCCESS) {
      LOG_WARN("UPDATE: failed to fetch next record. rc=%d", rc);
      scanner->close_scan();
      delete scanner;
      return rc;
    }
    LOG_INFO("UPDATE: got record, rid=%s", current_record.rid().to_string().c_str());

    // 检查 WHERE 条件
    bool match = true;
    if (filter_stmt != nullptr) {
      const vector<FilterUnit *> &filter_units = filter_stmt->filter_units();
      LOG_INFO("UPDATE: checking %zu filter units", filter_units.size());

      for (size_t i = 0; i < filter_units.size(); i++) {
        const FilterUnit *unit = filter_units[i];
        CompOp comp_op = unit->comp();

        Value left_val;
        Value right_val;

        if (unit->left().is_attr) {
          left_val.set_type(unit->left().field.attr_type());
          left_val.set_data(
              const_cast<char *>(current_record.data() + unit->left().field.meta()->offset()),
              unit->left().field.meta()->len());
        } else {
          left_val = unit->left().value;
        }

        if (unit->right().is_attr) {
          right_val.set_type(unit->right().field.attr_type());
          right_val.set_data(
              const_cast<char *>(current_record.data() + unit->right().field.meta()->offset()),
              unit->right().field.meta()->len());
        } else {
          right_val = unit->right().value;
        }

        int cmp_result = left_val.compare(right_val);
        bool unit_match = false;

        switch (comp_op) {
          case EQUAL_TO:   unit_match = (cmp_result == 0); break;
          case LESS_THAN:  unit_match = (cmp_result < 0);  break;
          case GREAT_THAN: unit_match = (cmp_result > 0);  break;
          case LESS_EQUAL: unit_match = (cmp_result <= 0); break;
          case GREAT_EQUAL: unit_match = (cmp_result >= 0);break;
          case NOT_EQUAL:  unit_match = (cmp_result != 0); break;
          default: break;
        }

        LOG_INFO("UPDATE: filter[%zu] comp=%d cmp=%d match=%d", i, comp_op, cmp_result, unit_match);

        if (!unit_match) {
          match = false;
          break;
        }
      }
    }

    if (!match) {
      LOG_INFO("UPDATE: record does not match, skipping");
      continue;
    }

    // 创建新记录
    Record new_record;
    rc = new_record.copy_data(current_record.data(), current_record.len());
    if (rc != RC::SUCCESS) {
      LOG_WARN("UPDATE: failed to copy record data. rc=%d", rc);
      scanner->close_scan();
      delete scanner;
      return rc;
    }
    new_record.set_rid(current_record.rid());

    // 写入新值
    char *field_data = new_record.data() + field_meta->offset();
    Field tmp_field(table, field_meta);

    AttrType field_type = field_meta->type();
    LOG_INFO("UPDATE: setting field type=%d offset=%d len=%d", field_type, field_meta->offset(), field_meta->len());

    if (field_type == AttrType::INTS) {
      int int_val = new_value.get_int();
      memcpy(field_data, &int_val, sizeof(int));
    } else if (field_type == AttrType::FLOATS) {
      float float_val = new_value.get_float();
      memcpy(field_data, &float_val, sizeof(float));
    } else if (field_type == AttrType::CHARS || field_type == AttrType::TEXTS) {
      const string &str_val = new_value.get_string();
      tmp_field.copy(str_val.c_str(), field_data);
    } else {
      const char *src_data = new_value.data();
      tmp_field.copy(src_data, field_data);
    }

    // 更新记录
    rc = table->update_record_with_trx(current_record, new_record, trx);
    if (rc != RC::SUCCESS) {
      LOG_WARN("UPDATE: failed to update record. rc=%d", rc);
      scanner->close_scan();
      delete scanner;
      return rc;
    }

    updated_count++;
    LOG_INFO("UPDATE: record updated, total=%d", updated_count);
  }

  scanner->close_scan();
  delete scanner;

  LOG_INFO("UPDATE: table '%s' done, %d records updated", table->name(), updated_count);
  return RC::SUCCESS;
}