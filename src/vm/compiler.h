#pragma once

#include "vm.h"
#include <cstdint>
#include <string>
#include <sys/types.h>
#include <vector>
#include "../dy_types.h"
#include "../frontend/ast.h"

#define CMPLR_ERR(err_msg) cerr << "compiler: " << err_msg << "\n"; exit(EXIT_FAILURE)
#define CMPLR_WARN(warn_msg) cerr << "compiler: " << warn_msg << "\n"

#define PUSH(v)    chunk->pushConst(v)
#define EMIT(byte) chunk->emit(byte)
#define EMIT_U16(x) chunk->emit_u16(x)
#define EMIT_U32(x) chunk->emit_u32(x)



struct Chunk {
  std::vector<uint8_t> code;
  std::vector<Value> constants;

  uint16_t pushConst(Value v);
  void emit(uint8_t byte);
  void emit_u16(uint16_t x);
  void emit_u32(uint32_t x);
};

struct Compiler {
  Chunk* chunk;

  // loop patching stacks
  struct LoopCtx {
    uint32_t start_ip; // where the conditon start (loop header)
    uint32_t continue_target_ip; // where "continue" should jump  (usually before inc)
    std::vector<uint32_t> breaks; // list of u32 operand positions to patch to end
    std::vector<uint32_t> conts; // list of u32 operand positions to patch to continue_target
  };

  std::vector<LoopCtx> loops;
  
  void emit_expr(Node* n);
  void emit_stmt(Node* n);
  void emit_program(Node* root);


  // helpers
  uint32_t current_ip() const;
  uint32_t emit_jump(uint8_t op);
  void patch_u32(uint32_t at_pos, uint32_t value);
  void emit_jump_to(uint8_t op, uint32_t addr);

  void emit_store_lvalue(Node* lhs);
  void emit_load_lvalue(Node* lhs);

};

