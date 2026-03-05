#pragma once

#include <cstdint>
#include <string_view>
#include <vector>
enum Type {
  I64,
  F64,
  Bool,
  Str,
  Array
};

struct Value {
  Type type;
  union {
    int64_t i64;
    double f64;
    bool flag;
    uint32_t sym;
  }as;
};
