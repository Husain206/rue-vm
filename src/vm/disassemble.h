// disassemble.h
#pragma once

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "../dy_types.h"
#include "../interner/interner.h"
#include "compiler.h"
#include "vm.h"

static inline uint8_t read_u8(const std::vector<uint8_t>& code, size_t& ip){
  uint8_t byte = code[ip++];
  return byte;
}

static inline uint16_t read_u16(const std::vector<uint8_t>& code, size_t& ip){
  uint16_t lowB  = code[ip++];
  uint16_t highB = code[ip++];
  return (uint16_t)(lowB | (highB << 8));
}

static inline uint32_t read_u32(const std::vector<uint8_t>& code, size_t& ip){
  uint32_t b0 = code[ip++];
  uint32_t b1 = code[ip++];
  uint32_t b2 = code[ip++];
  uint32_t b3 = code[ip++];
  return (uint32_t)(b0 | (b1 << 8) | (b2 << 16) | (b3 << 24));
}

static inline void print_value(const Value& v, interner_id* ids){
  switch (v.type) {
    case I64:  std::cout << v.as.i64; break;
    case F64:  std::cout << v.as.f64; break;
    case Bool: std::cout << (v.as.flag ? "true" : "false"); break;
    case Str:
      if(ids) std::cout << '"' << ids->view(v.as.sym) << '"';
      else    std::cout << "sym(" << v.as.sym << ")";
      break;
    default:
      std::cout << "<unknown>";
      break;
  }
}

static inline std::string_view op_name(uint8_t op){
  switch (op) {
    case B_CONST:        return "PUSH";
    case B_NULL:        return "B_NULL";
    case B_POP:         return "B_POP";
    case B_DUP:         return "B_DUP";

    case B_LOAD_GLOBAL: return "B_LOAD_GLOBAL";
    case B_STORE_GLOBAL:return "B_STORE_GLOBAL";
    case B_LOAD_LOCAL:  return "B_LOAD_LOCAL";
    case B_STORE_LOCAL: return "B_STORE_LOCAL";

    case B_ADD:         return "B_ADD";
    case B_SUB:         return "B_SUB";
    case B_MUL:         return "B_MUL";
    case B_DIV:         return "B_DIV";
    case B_MOD:         return "B_MOD";
    case B_POW:         return "B_POW";
    case B_EQ:          return "B_EQ";

    case B_NEG:         return "B_NEG";

    case B_AND:         return "B_AND";
    case B_OR:          return "B_OR";
    case B_NOT:         return "B_NOT";

    case B_EQEQ:        return "B_EQEQ";
    case B_NEQ:         return "B_NEQ";
    case B_LT:          return "B_LT";
    case B_GT:          return "B_GT";
    case B_LE:          return "B_LE";
    case B_GE:          return "B_GE";

    case B_JNZ:         return "B_JNZ";
    case B_JZ:          return "B_JZ";
    case B_LOOP:        return "B_LOOP";
    case B_JMP: return "B_JMP";

    case B_PRINT:       return "B_PRINT";
    case B_READLINE:    return "B_READLINE";

    case B_CALL:        return "B_CALL";
    case B_RET:         return "B_RET";
    case B_CLOUSERS:    return "B_CLOUSERS";
    default:            return "B_<UNKNOWN>";
  }
}

static inline void print_bytes(const Chunk& chunk, size_t start, size_t end){
  // hex bytes: "01 00 2a ..."
  for(size_t i = start; i < end && i < chunk.code.size(); i++){
    std::cout << std::hex << std::setw(2) << std::setfill('0')
              << (int)chunk.code[i] << " ";
  }
  std::cout << std::dec << std::setfill(' ');
}

static inline void disassemble_constants(const Chunk& chunk, interner_id* ids){
  std::cout << "== CONSTANTS (" << chunk.constants.size() << ") ==\n";
  for(size_t i = 0; i < chunk.constants.size(); i++){
    std::cout << std::setw(4) << i << "  ";
    print_value(chunk.constants[i], ids);
    std::cout << "\n";
  }
  std::cout << "\n";
}

static inline size_t operand_size_for(uint8_t op){
  switch (op) {
    // u16 operands
    case B_CONST:
    case B_LOAD_GLOBAL:
    case B_STORE_GLOBAL:
    case B_LOAD_LOCAL:
    case B_STORE_LOCAL:
    case B_CALL:       // currently decoding as u16 argc
    case B_READLINE:
      return 2;

    // u32 operands
    case B_JNZ:
    case B_JZ:
    case B_JMP: 
    case B_LOOP:
      return 4;

    default:
      return 0;
  }
}

static inline void disassemble_chunk(const Chunk& chunk, interner_id* ids){
  disassemble_constants(chunk, ids);

  // Pass 1: collect jump targets -> labels
  std::unordered_map<uint32_t, uint32_t> label_id; // addr -> label number
  uint32_t next_label = 0;

  auto add_label = [&](uint32_t addr){
    if(!label_id.count(addr)) label_id[addr] = next_label++;
  };

  {
    size_t ip = 0;
    while(ip < chunk.code.size()){
      uint8_t op = chunk.code[ip++];

      if(op == B_JMP || op == B_JNZ || op == B_JZ || op == B_LOOP){
        uint32_t addr = read_u32(chunk.code, ip);
        add_label(addr);
      } else {
        ip += operand_size_for(op);
      }
    }
  }

  std::cout << "=== BYTECODE (" << chunk.code.size() << " bytes) ===\n";
  std::cout << "off   bytes                      opcode          operands\n";
  std::cout << "----  -------------------------  -------------  -------------------------\n";

  size_t ip = 0;
  while(ip < chunk.code.size()){
    size_t offset = ip;

    if(label_id.count((uint32_t)offset)){
      std::cout << "L" << label_id[(uint32_t)offset] << ":\n";
    }

    uint8_t op = chunk.code[ip++];
    size_t operand_start = ip;

    std::cout << std::setw(4) << offset << "  ";

    std::cout << ""; // placeholder

    size_t temp_ip = ip;
    if(op == B_JMP || op == B_JNZ || op == B_JZ || op == B_LOOP) temp_ip += 4;
    else temp_ip += operand_size_for(op);

    print_bytes(chunk, offset, temp_ip);
    size_t printed = (temp_ip - offset);
    size_t pad_bytes = (printed < 9) ? (9 - printed) : 0;
    for(size_t i = 0; i < pad_bytes; i++) std::cout << "   ";

    std::cout << "  " << std::setw(13) << op_name(op) << "  ";

    switch (op) {
      case B_CONST: {
        uint16_t k = read_u16(chunk.code, ip);
        std::cout << "k=" << k << "  ";
        if(k < chunk.constants.size()) print_value(chunk.constants[k], ids);
        else std::cout << "<bad const index>";
        break;
      }

      case B_LOAD_GLOBAL:
      case B_STORE_GLOBAL: {
        uint16_t sym = read_u16(chunk.code, ip);
        std::cout << "sym=" << sym;
        if(ids) std::cout << "  (" << ids->view(sym) << ")";
        break;
      }

      case B_LOAD_LOCAL:
      case B_STORE_LOCAL: {
        uint16_t slot = read_u16(chunk.code, ip);
        std::cout << "slot=" << slot;
        break;
      }

      case B_JNZ:
      case B_JZ:
      case B_LOOP:
      case B_JMP: {
        uint32_t addr = read_u32(chunk.code, ip);
        std::cout << "addr=" << addr;
        if(label_id.count(addr)) std::cout << "  (L" << label_id[addr] << ")";
        break;
      }

      case B_CALL: {
        uint16_t argc = read_u16(chunk.code, ip); // currently u16 in disasm
        std::cout << "argc=" << argc;
        break;
      }

      case B_READLINE: {
        uint16_t sym = read_u16(chunk.code, ip);
        std::cout << "sym=" << sym;
        if(ids) std::cout << "  (" << ids->view(sym) << ")";
        break;
      }

      default:
        break;
    }

    std::cout << "\n";
  }

  std::cout << "==============================\n";
}
