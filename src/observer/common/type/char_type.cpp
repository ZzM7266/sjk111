/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

#include "common/lang/comparator.h"
#include "common/log/log.h"
#include "common/type/char_type.h"
#include "common/value.h"
#include "common/sys/rc.h"
#include <sstream>
#include <cstring>

int CharType::compare(const Value &left, const Value &right) const
{
  ASSERT(left.attr_type() == AttrType::CHARS && right.attr_type() == AttrType::CHARS, "invalid type");
  return common::compare_string(
      (void *)left.data(), left.length(), (void *)right.data(), right.length());
}

RC CharType::set_value_from_str(Value &val, const string &data) const
{
  val.set_string(data.c_str());
  return RC::SUCCESS;
}

// 唯一的cast_to方法（无重复）
RC CharType::cast_to(const Value &val, AttrType type, Value &result) const
{
  if (val.attr_type() != AttrType::CHARS) {
    LOG_WARN("CharType cast_to only support CHARS source type, got %d", static_cast<int>(val.attr_type()));
    return RC::INVALID_ARGUMENT;
  }

  const char *val_str = val.data();
  int val_len = val.length();

  switch (type) {
    case AttrType::CHARS:
      result.set_string(val_str, val_len);
      return RC::SUCCESS;
    case AttrType::TEXTS: {
      // ✅ 修复：原生接口，无 set_text()！
      result.set_type(AttrType::TEXTS);
      result.set_string(val_str, val_len);
      return RC::SUCCESS;
    }
    case AttrType::INTS:
      result.set_int(atoi(val_str));
      return RC::SUCCESS;
    case AttrType::FLOATS:
      result.set_float(atof(val_str));
      return RC::SUCCESS;
    case AttrType::BOOLEANS:
      result.set_boolean(strcmp(val_str, "true") == 0 || strcmp(val_str, "1") == 0);
      return RC::SUCCESS;
    case AttrType::UNDEFINED:
    case AttrType::VECTORS:
    case AttrType::MAXTYPE:
    default:
      LOG_WARN("CharType cast_to not support target type: %d", static_cast<int>(type));
      return RC::UNIMPLEMENTED;
  }
}

// ✅ 修复：标准 cast_cost，支持 CHAR→TEXT 低成本转换
int CharType::cast_cost(AttrType type)
{
  switch (type) {
    case AttrType::CHARS:    return 0;
    case AttrType::TEXTS:    return 1;   // 允许 CHAR 转 TEXT
    case AttrType::INTS:     return 2;
    case AttrType::FLOATS:   return 2;
    case AttrType::BOOLEANS: return 3;
    default:                 return INT32_MAX;
  }
}

RC CharType::to_string(const Value &val, string &result) const
{
  stringstream ss;
  ss << val.data();
  result = ss.str();
  return RC::SUCCESS;
}