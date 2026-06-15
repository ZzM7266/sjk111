/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

#pragma once

#include "sql/stmt/stmt.h"
#include "observer/storage/db/db.h"       // 已修正的db.h路径
#include "common/lang/string.h"
#include "sql/parser/parse_defs.h"        // 包含CreateIndexSqlNode定义
#include "observer/storage/table/table.h" // 包含Table/FieldMeta定义

class CreateIndexStmt : public Stmt {
public:
  // 构造函数：支持多字段索引
  CreateIndexStmt(Table *table, const vector<FieldMeta *> &field_metas, const std::string &index_name)
    : table_(table), field_metas_(field_metas), index_name_(index_name)
  {
    // 保持向后兼容
    if (!field_metas.empty()) {
      field_meta_ = field_metas[0];
    }
  }

  // 兼容单字段的构造函数
  CreateIndexStmt(Table *table, FieldMeta *field_meta, const std::string &index_name)
    : table_(table), field_meta_(field_meta), index_name_(index_name)
  {
    field_metas_.push_back(field_meta);
  }

  ~CreateIndexStmt() override = default;

  // Stmt类型标识（MiniOB标准）
  StmtType type() const override { return StmtType::CREATE_INDEX; }

  // 适配executor调用的成员方法（无缺失）
  Table *table() const { return table_; }
  FieldMeta *field_meta() const { return field_meta_; }
  const vector<FieldMeta *> &field_metas() const { return field_metas_; }
  const std::string &index_name() const { return index_name_; }

  // 仅声明一次静态create方法（无重复定义）
  static RC create(Db *db, const CreateIndexSqlNode &create_index, Stmt *&stmt);

private:
  // 成员变量与构造函数一一对应（无冗余/缺失）
  Table                *table_;
  FieldMeta            *field_meta_ = nullptr;  // 单字段时使用
  vector<FieldMeta *>   field_metas_;            // 多字段时使用
  std::string           index_name_;
};