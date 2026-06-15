#include "sql/operator/update_physical_operator.h"
#include "common/sys/rc.h"

UpdatePhysicalOperator::UpdatePhysicalOperator(
    Table *table, const FieldMeta *field_meta, Value value, FilterStmt *filter_stmt)
    : table_(table), field_meta_(field_meta), value_(std::move(value)), filter_stmt_(filter_stmt)
{}

RC UpdatePhysicalOperator::open(Trx *trx)
{
  return RC::UNIMPLEMENTED;
}

RC UpdatePhysicalOperator::next()
{
  return RC::RECORD_EOF;
}

RC UpdatePhysicalOperator::close()
{
  return RC::SUCCESS;
}

Tuple *UpdatePhysicalOperator::current_tuple()
{
  return nullptr;
}