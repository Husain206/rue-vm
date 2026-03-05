#pragma once

#include "../frontend/lexer.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

using namespace std;

typedef enum {
      n_null,
      n_num,
      n_str,
      n_id,
      n_unary,
      n_binary,
      n_assign,
      n_set,
      n_print,
      n_input,
      n_ala,
      n_if,
      n_else,
      n_for_loop,
      n_block,
      n_expr_stmt,
      n_break,
      n_continue,
      n_fn_dec,
      n_fn_call,
      n_return,
      n_ternary,
      n_array,
      n_index,
      n_struct,
      n_struct_init,
      n_struct_field,
      n_enum,
      n_method,
      n_extern,
      n_import,
} NodeType;

static inline uint8_t expected_arity(NodeType t);

struct Node {
   
  NodeType type;
  uint32_t interner = UINT32_MAX;
  TokenType op = EoF;

  bool num_is_float = false;
  union{ int64_t i64; double f64; } lit{};
    
  vector<unique_ptr<Node>> children;

  Node(NodeType k) : type(k) {
    auto cap = expected_arity(k);
    if(cap) children.reserve(cap);
  }
};

static inline uint8_t expected_arity(NodeType t) {
  switch (t) {
    case n_unary: return 1;
    case n_binary: return 2;
    case n_assign: return 2;
    case n_set: return 2;         // id + value
    case n_expr_stmt: return 1;
    case n_print: return 2;       // usually 1+, but reserve a little
    case n_input: return 1;
    case n_ala: return 2;         // cond + block
    case n_if: return 3;          // cond + then + optional else/elif
    case n_for_loop: return 4;    // init + cond + inc + body
    case n_fn_dec: return 4;      // params + body (params vary) reserve small
    case n_fn_call: return 2;     // callee + args...
    case n_return: return 1;      // optional expr
    case n_ternary: return 3;
    case n_array: return 4;       // arbitrary, reserve small
    case n_index: return 2;
    case n_struct: return 4;      // fields vary
    case n_struct_init: return 4; // values vary
    case n_struct_field: return 2;// base + field
    case n_enum: return 4;        // variants vary
    case n_extern: return 4;      // name + up to 3 strings (you store strings in children)
    case n_import: return 0;
    case n_block: return 8;       // good default
    default: return 0;
  }
}
