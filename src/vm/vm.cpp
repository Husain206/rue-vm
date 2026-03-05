#include "vm.h"
#include "compiler.h"   
#include <cmath>
#include <stdexcept>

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

static inline void vm_runtime_error(const char* msg){
  throw std::runtime_error(msg);
}

static inline bool truthy(const Value& v){
  switch (v.type) {
    case Bool: return v.as.flag;
    case I64:  return v.as.i64 != 0;
    case F64:  return v.as.f64 != 0.0;
    case Str:  return v.as.sym != 0; // non-empty string would require interner lookup
    default:   return false;
  }
}

static inline Value make_null(){
  Value v{};
  v.type = I64;
  v.as.i64 = 0;
  return v;
}

static inline void print_value_vm(const Value& v, interner_id* ids){
  switch (v.type) {
    case I64:  std::cout << v.as.i64; break;
    case F64:  std::cout << v.as.f64; break;
    case Bool: std::cout << (v.as.flag ? "true" : "false"); break;
    case Str:
      if(ids) std::cout << ids->view(v.as.sym);
      else std::cout << "sym(" << v.as.sym << ")";
      break;
    default:
      std::cout << "<unknown>";
      break;
  }
}

static inline Value to_bool(bool b){
  Value v{};
  v.type = Bool;
  v.as.flag = b;
  return v;
}

static inline bool both_i64(const Value& a, const Value& b){ return a.type == I64 && b.type == I64; }
static inline bool both_f64(const Value& a, const Value& b){ return a.type == F64 && b.type == F64; }

static inline Value number_add(const Value& a, const Value& b){
  if(both_i64(a,b)){ Value r{}; r.type = I64; r.as.i64 = a.as.i64 + b.as.i64; return r; }
  if(both_f64(a,b)){ Value r{}; r.type = F64; r.as.f64 = a.as.f64 + b.as.f64; return r; }
  if(a.type == I64 && b.type == F64){ Value r{}; r.type = F64; r.as.f64 = (double)a.as.i64 + b.as.f64; return r; }
  if(a.type == F64 && b.type == I64){ Value r{}; r.type = F64; r.as.f64 = a.as.f64 + (double)b.as.i64; return r; }
  vm_runtime_error("ADD: operands must be numbers");
  return make_null();
}

static inline Value number_sub(const Value& a, const Value& b){
  if(both_i64(a,b)){ Value r{}; r.type = I64; r.as.i64 = a.as.i64 - b.as.i64; return r; }
  if(both_f64(a,b)){ Value r{}; r.type = F64; r.as.f64 = a.as.f64 - b.as.f64; return r; }
  if(a.type == I64 && b.type == F64){ Value r{}; r.type = F64; r.as.f64 = (double)a.as.i64 - b.as.f64; return r; }
  if(a.type == F64 && b.type == I64){ Value r{}; r.type = F64; r.as.f64 = a.as.f64 - (double)b.as.i64; return r; }
  vm_runtime_error("SUB: operands must be numbers");
  return make_null();
}

static inline Value number_mul(const Value& a, const Value& b){
  if(both_i64(a,b)){ Value r{}; r.type = I64; r.as.i64 = a.as.i64 * b.as.i64; return r; }
  if(both_f64(a,b)){ Value r{}; r.type = F64; r.as.f64 = a.as.f64 * b.as.f64; return r; }
  if(a.type == I64 && b.type == F64){ Value r{}; r.type = F64; r.as.f64 = (double)a.as.i64 * b.as.f64; return r; }
  if(a.type == F64 && b.type == I64){ Value r{}; r.type = F64; r.as.f64 = a.as.f64 * (double)b.as.i64; return r; }
  vm_runtime_error("MUL: operands must be numbers");
  return make_null();
}

static inline Value number_div(const Value& a, const Value& b){
  double da = (a.type == I64) ? (double)a.as.i64 : (a.type == F64 ? a.as.f64 : 0.0);
  double db = (b.type == I64) ? (double)b.as.i64 : (b.type == F64 ? b.as.f64 : 0.0);
  if(!(a.type == I64 || a.type == F64) || !(b.type == I64 || b.type == F64))
    vm_runtime_error("DIV: operands must be numbers");
  if(db == 0.0) vm_runtime_error("DIV: division by zero");
  Value r{};
  r.type = F64;
  r.as.f64 = da / db;
  return r;
}

static inline Value number_mod(const Value& a, const Value& b){
  if(a.type == I64 && b.type == I64){
    if(b.as.i64 == 0) vm_runtime_error("MOD: division by zero");
    Value r{};
    r.type = I64;
    r.as.i64 = a.as.i64 % b.as.i64;
    return r;
  }
  vm_runtime_error("MOD: operands must be i64");
  return make_null();
}

static inline Value number_pow(const Value& a, const Value& b){
  if(!(a.type == I64 || a.type == F64) || !(b.type == I64 || b.type == F64))
    vm_runtime_error("POW: operands must be numbers");
  double da = (a.type == I64) ? (double)a.as.i64 : a.as.f64;
  double db = (b.type == I64) ? (double)b.as.i64 : b.as.f64;
  Value r{};
  r.type = F64;
  r.as.f64 = std::pow(da, db);
  return r;
}

static inline bool value_eq(const Value& a, const Value& b){
  if(a.type != b.type){
    if((a.type == I64 || a.type == F64) && (b.type == I64 || b.type == F64)){
      double da = (a.type == I64) ? (double)a.as.i64 : a.as.f64;
      double db = (b.type == I64) ? (double)b.as.i64 : b.as.f64;
      return da == db;
    }
    return false;
  }
  switch(a.type){
    case I64:  return a.as.i64 == b.as.i64;
    case F64:  return a.as.f64 == b.as.f64;
    case Bool: return a.as.flag == b.as.flag;
    case Str:  return a.as.sym == b.as.sym;
    default:   return false;
  }
}

static inline int compare_numbers(const Value& a, const Value& b){
  if(!((a.type == I64 || a.type == F64) && (b.type == I64 || b.type == F64)))
    vm_runtime_error("comparison: operands must be numbers");
  double da = (a.type == I64) ? (double)a.as.i64 : a.as.f64;
  double db = (b.type == I64) ? (double)b.as.i64 : b.as.f64;
  if(da < db) return -1;
  if(da > db) return 1;
  return 0;
}

void VM::run(const Chunk& chunk){
  size_t ip = 0;

  auto push = [&](const Value& v){ stack.push_back(v); };
  auto pop  = [&]()->Value{
    if(stack.empty()) vm_runtime_error("stack underflow");
    Value v = stack.back();
    stack.pop_back();
    return v;
  };
  auto peek = [&](size_t depth)->Value{
    if(stack.size() <= depth) vm_runtime_error("stack underflow");
    return stack[stack.size() - 1 - depth];
  };

  while(ip < chunk.code.size()){
    uint8_t op = chunk.code[ip++];

    switch(op){
      case B_CONST: {
        uint16_t k = read_u16(chunk.code, ip);
        if(k >= chunk.constants.size()) vm_runtime_error("bad constant index");
        push(chunk.constants[k]);
        break;
      }

      case B_NULL: {
        push(make_null());
        break;
      }

      case B_POP: {
        (void)pop();
        break;
      }
      case B_DUP: {
        Value v = peek(0);
        push(v);
        break;
      }

      case B_LOAD_GLOBAL: {
        uint16_t sym = read_u16(chunk.code, ip);
        auto it = globals.find(sym);
        if(it == globals.end()) vm_runtime_error("undefined global");
        push(it->second);
        break;
      }
      case B_STORE_GLOBAL: {
        uint16_t sym = read_u16(chunk.code, ip);
        Value v = pop();
        globals[sym] = v;
        break;
      }

      case B_LOAD_LOCAL:
      case B_STORE_LOCAL:
        vm_runtime_error("locals not implemented yet");
        break;

      case B_NEG: {
        Value a = pop();
        if(a.type == I64){ a.as.i64 = -a.as.i64; push(a); break; }
        if(a.type == F64){ a.as.f64 = -a.as.f64; push(a); break; }
        vm_runtime_error("NEG expects number");
        break;
      }

      case B_NOT: {
        Value a = pop();
        push(to_bool(!truthy(a)));
        break;
      }

      case B_ADD: {
        Value b = pop(); Value a = pop();
        push(number_add(a,b));
        break;
      }
      case B_SUB: {
        Value b = pop(); Value a = pop();
        push(number_sub(a,b));
        break;
      }
      case B_MUL: {
        Value b = pop(); Value a = pop();
        push(number_mul(a,b));
        break;
      }
      case B_DIV: {
        Value b = pop(); Value a = pop();
        push(number_div(a,b));
        break;
      }
      case B_MOD: {
        Value b = pop(); Value a = pop();
        push(number_mod(a,b));
        break;
      }
      case B_POW: {
        Value b = pop(); Value a = pop();
        push(number_pow(a,b));
        break;
      }

      case B_AND: {
        Value b = pop(); Value a = pop();
        push(to_bool(truthy(a) && truthy(b)));
        break;
      }
      case B_OR: {
        Value b = pop(); Value a = pop();
        push(to_bool(truthy(a) || truthy(b)));
        break;
      }

      case B_EQEQ: {
        Value b = pop(); Value a = pop();
        push(to_bool(value_eq(a,b)));
        break;
      }
      case B_NEQ: {
        Value b = pop(); Value a = pop();
        push(to_bool(!value_eq(a,b)));
        break;
      }
      case B_LT: {
        Value b = pop(); Value a = pop();
        push(to_bool(compare_numbers(a,b) < 0));
        break;
      }
      case B_GT: {
        Value b = pop(); Value a = pop();
        push(to_bool(compare_numbers(a,b) > 0));
        break;
      }
      case B_LE: {
        Value b = pop(); Value a = pop();
        push(to_bool(compare_numbers(a,b) <= 0));
        break;
      }
      case B_GE: {
        Value b = pop(); Value a = pop();
        push(to_bool(compare_numbers(a,b) >= 0));
        break;
      }

      case B_JMP: {
        uint32_t addr = read_u32(chunk.code, ip);
        ip = (size_t)addr;
        break;
      }

      case B_JZ: {
        uint32_t addr = read_u32(chunk.code, ip);
        Value cond = pop();
        if(!truthy(cond)) ip = (size_t)addr;
        break;
      }

      case B_JNZ: {
        uint32_t addr = read_u32(chunk.code, ip);
        Value cond = pop();
        if(truthy(cond)) ip = (size_t)addr;
        break;
      }

      case B_LOOP: {
        uint32_t addr = read_u32(chunk.code, ip);
        ip = (size_t)addr;
        break;
      }

      case B_PRINT: {
        Value v = pop();
        print_value_vm(v, ids);
        break;
      }

      case B_READLINE: {
        uint16_t sym = read_u16(chunk.code, ip);
        std::string line;
        std::getline(std::cin, line);

        if(!ids) vm_runtime_error("READLINE requires interner_id* in VM");
        uint32_t sid = ids->intern(line);

        Value v{};
        v.type = Str;
        v.as.sym = sid;
        globals[sym] = v;
        break;
      }

      case B_RET:
        return;

      case B_CALL:
      case B_CLOUSERS:
      case B_EQ:
        vm_runtime_error("opcode not implemented yet");
        break;

      default:
        vm_runtime_error("unknown opcode");
        break;
    }
  }
}
