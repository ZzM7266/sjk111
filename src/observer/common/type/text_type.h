#pragma once
#include "common/type/data_type.h"

class TextType : public DataType
{
public:
  TextType() : DataType(AttrType::TEXTS) {}
  virtual ~TextType() = default;

  // 比较两个TEXT值（用于排序、条件判断）
  int compare(const Value &left, const Value &right) const override;

  // 从字符串解析TEXT值（INSERT语句中使用）
  RC set_value_from_str(Value &val, const std::string &data) const override;

  // 类型转换（支持其他类型转TEXT，或TEXT转其他类型）
  RC cast_to(const Value &val, AttrType type, Value &result) const override;

  // 计算类型转换的成本（优化器选择转换路径时使用）
  int cast_cost(AttrType type) override;

  // 将TEXT值转为字符串（日志、查询结果输出）
  RC to_string(const Value &val, std::string &result) const override;
};