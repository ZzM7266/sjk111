/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

#include "common/type/text_type.h"
#include "common/value.h"
#include "common/lang/string.h"
#include "./src/common/sys/rc.h"   // 保留你原来的正确路径！不动！
#include "common/log/log.h"
#include <cstdlib>
#include <cstring>

int TextType::compare(const Value &left, const Value &right) const
{
  ASSERT(left.attr_type() == AttrType::TEXTS && right.attr_type() == AttrType::TEXTS,
         "TextType compare only support TEXTS type");

  const char *left_data = left.data();
  const char *right_data = right.data();
  std::string left_str(left_data ? left_data : "");
  std::string right_str(right_data ? right_data : "");
  return left_str.compare(right_str);
}

RC TextType::set_value_from_str(Value &val, const std::string &data) const
{
  val.set_type(AttrType::TEXTS);
  val.set_string(data.c_str(), data.length());
  return RC::SUCCESS;
}

RC TextType::cast_to(const Value &val, AttrType type, Value &result) const
{
  if (val.attr_type() != AttrType::TEXTS) {
    LOG_WARN("invalid data type for text cast");
    return RC::INVALID_ARGUMENT;
  }

  const char *str_data = val.data();
  std::string str(str_data ? str_data : "");

  switch (type) {
    case AttrType::TEXTS: {
      result = val;
      return RC::SUCCESS;
    }
    case AttrType::CHARS: {
      result.set_type(AttrType::CHARS);
      result.set_string(str_data, str.size());
      return RC::SUCCESS;
    }
    case AttrType::INTS: {
      int ival = atoi(str_data);
      result.set_int(ival);
      return RC::SUCCESS;
    }
    case AttrType::FLOATS: {
      float fval = atof(str_data);
      result.set_float(fval);
      return RC::SUCCESS;
    }
    case AttrType::BOOLEANS: {
      bool bval = (strcasecmp(str_data, "true") == 0 || strcmp(str_data, "1") == 0);
      result.set_boolean(bval);
      return RC::SUCCESS;
    }
    default: {
      return RC::UNSUPPORTED;
    }
  }
}

int TextType::cast_cost(AttrType type)
{
  if (type == AttrType::TEXTS)    return 0;
  if (type == AttrType::CHARS)    return 1;
  if (type == AttrType::INTS)     return 2;
  if (type == AttrType::FLOATS)   return 2;
  if (type == AttrType::BOOLEANS) return 3;
  return INT32_MAX;
}

RC TextType::to_string(const Value &val, std::string &result) const
{
  if (val.attr_type() != AttrType::TEXTS) {
    return RC::INVALID_ARGUMENT;
  }
  const char *data = val.data();
  result = (data != nullptr) ? std::string(data) : "";
  return RC::SUCCESS;
}