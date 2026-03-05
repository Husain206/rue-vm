#include "compiler.h"
#include "vm.h"

uint16_t Chunk::pushConst(Value v){
  constants.push_back(v);
  return (uint16_t)(constants.size() - 1);
}
void Chunk::emit(uint8_t byte){ code.push_back(byte); }
void Chunk::emit_u16(uint16_t x){
  emit((uint8_t)(x & 0xff));
  emit((uint8_t)((x >> 8) & 0xff));
}
void Chunk::emit_u32(uint32_t x){
  emit((uint8_t)(x & 0xff));
  emit((uint8_t)((x >> 8) & 0xff));
  emit((uint8_t)((x >> 16) & 0xff));
  emit((uint8_t)((x >> 24) & 0xff));
}

void Compiler::emit_store_lvalue(Node* lhs){
  if(!lhs){ CMPLR_ERR("null lhs"); }
  if(lhs->type != n_id){ CMPLR_ERR("assignment lhs must be identifier");}
  EMIT(B_STORE_GLOBAL);
  EMIT_U16((uint16_t)lhs->interner);
}

void Compiler::emit_load_lvalue(Node* lhs){
  if(!lhs){ CMPLR_ERR("null lhs");}
  if(lhs->type != n_id){ CMPLR_ERR("assignment lhs must be identifier");}
  EMIT(B_LOAD_GLOBAL);
  EMIT_U16((uint16_t)lhs->interner);
}


uint32_t Compiler::current_ip() const {
   return (uint32_t)chunk->code.size();
}

uint32_t Compiler::emit_jump(uint8_t op){
  EMIT(op);
  uint32_t patch_pos = current_ip();
  EMIT_U32(0); // placeholder
  return patch_pos;
}
void Compiler::patch_u32(uint32_t at_pos, uint32_t value){
  if(at_pos + 3 >= chunk->code.size()){ CMPLR_ERR("patch out of range"); }
  chunk->code[at_pos + 0] = (uint8_t)(value & 0xff);
  chunk->code[at_pos + 1] = (uint8_t)((value >> 8) & 0xff);
  chunk->code[at_pos + 2] = (uint8_t)((value >> 16) & 0xff);
  chunk->code[at_pos + 3] = (uint8_t)((value >> 24) & 0xff);
}
void Compiler::emit_jump_to(uint8_t op, uint32_t addr){
  EMIT(op);
  EMIT_U32(addr);
}

void Compiler::emit_expr(Node* n){
  if(!n){ CMPLR_ERR("null expr");}

  switch (n->type) {
    case n_null: {
      EMIT(B_NULL);
      return;
    }

    case n_num: {
      Value v{};
      if(n->num_is_float){
        v.type = F64;
        v.as.f64 = n->lit.f64;
        EMIT(B_CONST);
      } else {
        v.type = I64;
        v.as.i64 = n->lit.i64;
        EMIT(B_CONST);
      }
      uint16_t k = PUSH(v);
      EMIT_U16(k);
      return;
    }

    case n_str: {
      Value v{};
      v.type = Str;
      v.as.sym = n->interner;
      EMIT(B_CONST);
      uint16_t k = PUSH(v);
      EMIT_U16(k);
      return;
    }

    case n_id: {
      EMIT(B_LOAD_GLOBAL);
      EMIT_U16((uint16_t)n->interner);
      return;
    }

    case n_unary: {
      // children[0] is operand
      Node* operand = n->children[0].get();

      switch (n->op) {
        case MINUS: emit_expr(operand); EMIT(B_NEG); break;
        case NOT: emit_expr(operand);  EMIT(B_NOT); break;

        case INC:
        case DEC:{
          if (!operand || operand->type != n_id) {
             CMPLR_ERR("INC/DEC operand must be identifier for now");
          }

          emit_load_lvalue(operand);

          Value one{};
          one.type = I64;
          one.as.i64 = 1;
          EMIT(B_CONST);
          EMIT_U16(PUSH(one));

          if (n->op == INC) EMIT(B_ADD);
          else             EMIT(B_SUB);

          emit_store_lvalue(operand);

          emit_load_lvalue(operand);
          break;
        }
        default:
          CMPLR_ERR("unary op not implemented");
      }
      return;
    }

    case n_binary: {
      Node* lhs = n->children[0].get();
      Node* rhs = n->children[1].get();

      switch (n->op) {
        case PLUSEQ:
        case MINUSEQ:
        case MULEQ:
        case DIVEQ:
        case MODEQ: {
          if(lhs->type != n_id){ CMPLR_ERR("compound assign lhs must be id"); }

          emit_load_lvalue(lhs);
          emit_expr(rhs);

          switch(n->op){
            case PLUSEQ:  EMIT(B_ADD); break;
            case MINUSEQ: EMIT(B_SUB); break;
            case MULEQ:   EMIT(B_MUL); break;
            case DIVEQ:   EMIT(B_DIV); break;
            case MODEQ:   EMIT(B_MOD); break;
            default: break;
          }

          emit_store_lvalue(lhs);

          emit_load_lvalue(lhs);
          return;
        }
      default: break;
      }

      emit_expr(lhs);
      emit_expr(rhs);
      switch (n->op) {
        case PLUS:  EMIT(B_ADD); break;
        case MINUS: EMIT(B_SUB); break;
        case STAR:  EMIT(B_MUL); break;
        case SLASH: EMIT(B_DIV); break;
        case MOD:   EMIT(B_MOD); break;
        case POW:   EMIT(B_POW); break;

        case AND:   EMIT(B_AND); break;
        case OR:    EMIT(B_OR); break;

        case NOTEQ: EMIT(B_NEQ); break;
        case EQEQ:  EMIT(B_EQEQ); break;
        case LST:   EMIT(B_LT); break;
        case GRT:   EMIT(B_GT); break;
        case LQ:    EMIT(B_LE); break;
        case GQ:    EMIT(B_GE); break;

        default:
          CMPLR_ERR("binary op not implemented");
      }
      return;
    }

    case n_assign: {
      // children[0]=lhs, children[1]=rhs
      Node* lhs = n->children[0].get();
      Node* rhs = n->children[1].get();

      if(lhs->type != n_id){ CMPLR_ERR("assign lhs must be id for now"); }

      emit_expr(rhs);
      emit_store_lvalue(lhs);
      emit_load_lvalue(lhs);
      return;
    }

    case n_ternary: {
      // children: [cond, true_expr, false_expr]
      Node* cond = n->children[0].get();
      Node* texp = n->children[1].get();
      Node* fexp = n->children[2].get();

      emit_expr(cond);
      uint32_t jz_pos = emit_jump(B_JZ); 

      emit_expr(texp);
      uint32_t jmp_end = emit_jump(B_JMP); 

      // else target
      patch_u32(jz_pos, current_ip());
      emit_expr(fexp);

      patch_u32(jmp_end, current_ip());
      return;
    }

    case n_fn_call:
      CMPLR_ERR("fn_call not implemented yet");
      return;

    case n_array:
      CMPLR_ERR("array literal not implemented yet");
      return;

    case n_index:
      CMPLR_ERR("index not implemented yet");
      return;

    case n_struct_field:
    case n_struct_init:
      CMPLR_ERR("struct ops not implemented yet");
      return;

    default:
      CMPLR_ERR("expr not implemented");
  }
}

void Compiler::emit_stmt(Node* n){
  if(!n){ CMPLR_ERR("null stmt"); }

  switch (n->type) {
    case n_block: {
      for(auto& st : n->children) emit_stmt(st.get());
      return;
    }

    case n_expr_stmt: {
      emit_expr(n->children[0].get());
      EMIT(B_POP);
      return;
    }

    case n_set: {
      Node* id  = n->children[0].get(); 
      Node* val = n->children[1].get();
      emit_expr(val);
      EMIT(B_STORE_GLOBAL);
      EMIT_U16((uint16_t)id->interner);
      return;
    }

    case n_print: {
      for(auto& c : n->children){
        emit_expr(c.get());
        EMIT(B_PRINT);
      }
      return;
    }

    case n_input: {
      // children[0]  
      Node* id = n->children[0].get();
      if(id->type != n_id){ CMPLR_ERR("input expects identifier"); }
      EMIT(B_READLINE);
      EMIT_U16((uint16_t)id->interner);
      return;
    }

    case n_if: {
      // children: [cond, then_block, optional else_node or elif(n_if)]
      Node* cond = n->children[0].get();
      Node* then_block = n->children[1].get();

      emit_expr(cond);
      uint32_t jz_to_else = emit_jump(B_JZ);

      emit_stmt(then_block);

      if(n->children.size() < 3 || !n->children[2]){
        patch_u32(jz_to_else, current_ip());
        return;
      }

      uint32_t jmp_end = emit_jump(B_JMP);

      patch_u32(jz_to_else, current_ip());

      emit_stmt(n->children[2].get());

      patch_u32(jmp_end, current_ip());
      return;
    }

    case n_else: {
      for(auto& st : n->children) emit_stmt(st.get());
      return;
    }

    case n_ala:{
      // children: [cond, body]
      Node* cond = n->children[0].get();
      Node* body = n->children[1].get();

      LoopCtx ctx{};
      ctx.start_ip = current_ip();

      
      emit_expr(cond);
      uint32_t jz_to_end = emit_jump(B_JZ);
      loops.push_back(ctx);
      emit_stmt(body);
    
      loops.back().continue_target_ip = current_ip();
      
      emit_jump_to(B_LOOP, loops.back().start_ip);

      uint32_t end_ip = current_ip();
      patch_u32(jz_to_end, end_ip);

      for(uint32_t pos : loops.back().breaks) patch_u32(pos, end_ip);
      for(uint32_t pos : loops.back().conts)  patch_u32(pos, loops.back().continue_target_ip);

      loops.pop_back();
      return;
    }  
    case n_for_loop: {
      // children: [init, cond, inc, body]
      Node* init = n->children[0].get();
      Node* cond = n->children[1].get();
      Node* inc  = n->children[2].get();
      Node* body = n->children[3].get();

      if(init && init->type != n_null) emit_stmt(init);

      LoopCtx ctx{};
      ctx.start_ip = current_ip();

      emit_expr(cond);
      uint32_t jz_to_end = emit_jump(B_JZ);

      loops.push_back(ctx);
      emit_stmt(body);

      loops.back().continue_target_ip = current_ip();

      if(inc && inc->type != n_null){
        emit_expr(inc);
        EMIT(B_POP);
      }

      emit_jump_to(B_LOOP, loops.back().start_ip);

      uint32_t end_ip = current_ip();
      patch_u32(jz_to_end, end_ip);

      // patch breaks/continues recorded inside this loop
      for(uint32_t pos : loops.back().breaks) patch_u32(pos, end_ip);
      for(uint32_t pos : loops.back().conts)  patch_u32(pos, loops.back().continue_target_ip);

      loops.pop_back();
      return;
    }

    case n_break: {
      if(loops.empty()){ CMPLR_ERR("break used outside loop"); }
      uint32_t patch_pos = emit_jump(B_JMP);
      loops.back().breaks.push_back(patch_pos);
      return;
    }

    case n_continue: {
      if(loops.empty()){ CMPLR_ERR("continue used outside loop"); }
      uint32_t patch_pos = emit_jump(B_JMP);
      loops.back().conts.push_back(patch_pos);
      return;
    }

    case n_array:{
        
    }
    case n_fn_dec:
    case n_fn_call:
    case n_return:
    case n_struct:
    case n_enum:
    case n_extern:
    case n_import:
    case n_index:
    case n_struct_init:
    case n_struct_field:
      CMPLR_ERR("stmt not implemented yet");
      return;

    default:
      CMPLR_ERR("stmt not implemented for node type");
  }
}

void Compiler::emit_program(Node* root){
  if(!root || root->type != n_block){ CMPLR_ERR("program root must be n_block"); }
  for(auto& st : root->children) emit_stmt(st.get()); 
  EMIT(B_RET);
}
