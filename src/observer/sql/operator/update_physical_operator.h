#pragma once

#include "sql/operator/physical_operator.h"
#include "storage/table/table.h"
#include "sql/stmt/filter_stmt.h"
#include "common/value.h"

class UpdatePhysicalOperator : public PhysicalOperator
{
public:
  UpdatePhysicalOperator(Table *table, const FieldMeta *field_meta, Value value, FilterStmt *filter_stmt);
  virtual ~UpdatePhysicalOperator() = default;

  RC open(Trx *trx) override;
  RC next() override;
  RC close() override;
  Tuple *current_tuple() override;

private:
  Table *table_ = nullptr;
  const FieldMeta *field_meta_ = nullptr;
  Value value_;
  FilterStmt *filter_stmt_ = nullptr;
};