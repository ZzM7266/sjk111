#include "common/lang/string.h"
#include "common/type/attr_type.h"

// 对齐 AttrType 枚举顺序（必须严格对应：undefined, chars, ints, floats, vectors, booleans, texts）
const char *ATTR_TYPE_NAME[] = {"undefined", "chars", "ints", "floats", "texts", "vectors", "booleans"};

// 唯一的 attr_type_to_string 方法（已自动支持 TEXTS）
const char *attr_type_to_string(AttrType type)
{
  if (type >= AttrType::UNDEFINED && type < AttrType::MAXTYPE) {
    return ATTR_TYPE_NAME[static_cast<int>(type)];
  }
  return "unknown";
}

AttrType attr_type_from_string(const char *s)
{
  for (unsigned int i = 0; i < sizeof(ATTR_TYPE_NAME) / sizeof(ATTR_TYPE_NAME[0]); i++) {
    if (0 == strcasecmp(ATTR_TYPE_NAME[i], s)) {
      return static_cast<AttrType>(i);
    }
  }
  return AttrType::UNDEFINED;
}

bool is_numerical_type(AttrType type)
{
  return (type == AttrType::INTS || type == AttrType::FLOATS);
}

// ✅ 新增：TEXT 属于字符串类型，必须加入这里，否则会报错
bool is_string_type(AttrType type)
{
  return (type == AttrType::CHARS || type == AttrType::TEXTS);
}