#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>
#include "../dy_types.h"
#include "../interner/interner.h"

struct Chunk;

enum bytecode {
  // stack n consts
  // B_CONST_I64, // <i16>
  // B_CONST_F64, // <f16>
  // B_CONST_STR, // <sym>

  B_CONST, // <u16 index>
  
  B_NULL,
  B_POP,
  B_DUP,


  // vars
  B_LOAD_GLOBAL,  // <sym>
  B_STORE_GLOBAL, // <sym>
  B_LOAD_LOCAL,   // <u16 slot>
  B_STORE_LOCAL,  // <u16 slot>

  // binary
  B_ADD,
  B_SUB,
  B_MUL,
  B_DIV,
  B_MOD,
  B_POW,
  B_EQ,

  // unary
  B_NEG,

  // logical
  B_AND,
  B_OR,
  B_NOT,

  // comparsion
  B_EQEQ,
  B_NEQ,
  B_LT,
  B_GT,
  B_LE,
  B_GE,

  // control flow
  B_JMP, // <u32 addr>
  B_JNZ,  // <u32 addr>
  B_JZ,   // <u32 addr> pops
  B_LOOP, // <u32 addr> jmp backward optional

  // IO
  B_PRINT,
  B_READLINE, // <sym>

  // fn
  B_CALL, // <u16_argc>
  B_RET,
  B_CLOUSERS // <fn_index>  
};


struct VM {
  std::vector<Value> stack;
  std::unordered_map<uint32_t, Value> globals;

  interner_id* ids = nullptr;

  void reset(){
    stack.clear();
    globals.clear();
  }

  void run(const Chunk& chunk);
};
