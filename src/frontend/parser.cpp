#include "parser.h"
#include "ast.h"
#include "lexer.h"
#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>

const Token& Parser::peek() {
  return (!isAtEnd()) ? tokens[current] : tokens.back();
}

// Token Parser::peekNext() { return (!isAtEnd()) ? tokens[current + 1] :
// tokens.back(); }

// Token Parser::peekPre() { return (!isAtEnd()) ? tokens[current - 1] :
// Token{EoF, "", 0, 0}; }

const Token& Parser::next() {
  if (!isAtEnd())
    current++;
  return tokens[current - 1];
}

bool Parser::isAtEnd() {
  return current >= tokens.size() || tokens[current].type == EoF;
}

bool Parser::check(TokenType type) { return peek().type == type; }

bool Parser::match(TokenType type) {
  if (check(type)) {
    next();
    return true;
  }
  return false;
}

void Parser::consume(const TokenType &t, str msg) {
  if (!check(t)) {
    if (isAtEnd())
      std::cerr << "main.ru:<eof>: Error: " << msg << "\n";
    else
      std::cerr << "main.ru:" << peek().line << ":" << peek().col
              << ": Error: " << msg;
    exit(0);
  }
  next();
}

static const array<prec, TOKEN_TYPE_COUNT> PREC = []{
  array<prec, TOKEN_TYPE_COUNT> p{};
  p.fill(NONE);

  p[EQ] = ASS;
  p[PLUS] = SUM;
  p[MINUS] = SUM;
  p[PLUSEQ] = SUM;
  p[MINUSEQ] = SUM;

  p[STAR] = PRODUCT;
  p[SLASH] = PRODUCT;
  p[POW] = PRODUCT;
  p[MULEQ] = PRODUCT;
  p[DIVEQ] = PRODUCT;

  p[LST] = COMP;
  p[GRT] = COMP;
  p[LQ]  = COMP;
  p[GQ]  = COMP;
  p[NOTEQ] = COMP;
  p[EQEQ]  = COMP;
  p[OR] = COMP;
  p[AND] = COMP;
  p[MOD] = COMP;
  p[MODEQ] = COMP;
  p[BITWISE_OR] = COMP;
  p[BITWISE_XOR] = COMP;
  p[BITWISE_LEFT_SHIFT] = COMP;
  p[BITWISE_RIGHT_SHIFT] = COMP;
  p[QUES] = COMP;

  p[NOT] = PREFIX;
  p[ADDR] = PREFIX;
  p[DEREF] = PREFIX;
  p[INC] = PREFIX;
  p[DEC] = PREFIX;
  p[BITWISE_NOT] = PREFIX;

  p[LPRN] = CALL;
  p[LB]   = CALL;

  p[DOT] = POSTFIX;

  return p;
}();

inline prec get_prec(TokenType type){
  return PREC[static_cast<size_t>(type)];
}

unique_ptr<Node> Parser::parse() {
  auto block = make_unique<Node>(n_block);
  while (!isAtEnd()) {
    auto s = parse_stmt();
    if (s)
      block->children.push_back(std::move(s));
    else
      break;
  }
  return block;
}

unique_ptr<Node> Parser::parse_stmt() {
  if (check(SET)) {
    return parse_set();
  } else if (check(PRINT)) {
    return parse_print();
  } else if (check(ALA)) {
    return parse_ala();
  } else if (check(IF)) {
    return parse_if();
  } else if (check(FOR)) {
    return parse_for_loop();
  } else if(check(BREAK)){
    return parse_break();
  } else if(check(CONTINUE)){
    return parse_continue();
  } else if(check(FN)){
    return parse_fn();
  } else if(check(RETURN)) {
    return parse_return();
  } else if(check(INPUT)){
    return parse_input();
  } else if(check(STRUCT)){
    return parse_struct();
  } else if(check(ENUM)){
   return parse_enum();
  } else if(check(EXTERN)){
    return parse_extern();
  } else if (check(IMPORT)){
     return parse_import();
  } else {
 
  auto expr = parseExpr();
  if (expr) {
    consume(SEMIC, "Expected ';' after expression or unknown statement " + to_string(peek().line) + ":"
              + to_string(peek().col) + "\n");
    auto node = make_unique<Node>(n_expr_stmt);
    node->children.push_back(std::move(expr));
    return node;
    }
  }
  return nullptr;
}

unique_ptr<Node> Parser::parse_set() {
  next();
  Token name = next();
  if (name.type != IDENT) {
    std::cerr << "Expected identifier after 'set' at " << peek().line << ":"
              << peek().col << "\n";
    return nullptr;
  }

     auto node = make_unique<Node>(n_set);
     auto ident = make_unique<Node>(n_id);
     ident->interner = INTERN(name.lexeme); 
     node->children.push_back(std::move(ident));

  
     
  if(check(EQ)){
     consume(EQ, "");
     auto value = parseExpr();
     node->children.push_back(std::move(value));
     consume(SEMIC, "expected ';' at the end of set");
  } else 
     consume(SEMIC, "expected '=' in set");
  
    return node;
}



unique_ptr<Node> Parser::parse_print() {
  next();
  auto node = make_unique<Node>(n_print);

  while(!check(SEMIC) && !isAtEnd()){
  auto value = parseExpr();
  node->children.push_back(std::move(value));
  match(COMMA);
  }
  consume(SEMIC, "Expected ';' at the end of print\n");

  return node;
}

unique_ptr<Node> Parser::parse_input(){
  next();
  Token name = next();
  if(name.type != IDENT) {
        std::cerr << "Expected identifier after 'input' at "
                  << peek().line << ":" << peek().col << "\n";
        return nullptr;
    }

    auto node = make_unique<Node>(n_input);
    auto ident = make_unique<Node>(n_id);
    ident->interner = INTERN(name.lexeme);
    node->children.push_back(std::move(ident));

    consume(SEMIC, "Expected ';' at the end of print\n");
    return node;
}


unique_ptr<Node> Parser::parse_ala() {
  next();
  if(check(LPRN)) consume(LPRN, "expected '(' after ala\n");
  auto cond = parseExpr();
  if(check(RPRN)) consume(RPRN, "expected ')' after condition in ala\n");
  consume(LCB, "expected '{' after ')' in ala\n");

  auto body = make_unique<Node>(n_block);
  while (!check(RCB) && !isAtEnd()) {
    auto s = parse_stmt();
    if (s)
      body->children.push_back(std::move(s));
    else
      break;
  }
  consume(RCB, "expected '}' at the end of ala\n");

  auto wrapper = make_unique<Node>(n_ala);
  wrapper->children.push_back(std::move(cond));
  wrapper->children.push_back(std::move(body));
  return wrapper;
}

unique_ptr<Node> Parser::parse_if() {
  next();
  if(check(LPRN)) consume(LPRN, "expected '(' after if\n");
  auto cond = parseExpr();
  if(check(RPRN)) consume(RPRN, "expected ')' after condition in if\n");
  consume(LCB, "expected '{' after ')' in if\n");

  auto body = make_unique<Node>(n_block);
  while (!check(RCB) && !isAtEnd()) {
    auto s = parse_stmt();
    if (s)
      body->children.push_back(std::move(s));
    else
      break;
  }
  consume(RCB, "expected '}' at the end of if\n");

  auto node = make_unique<Node>(n_if);
  node->children.push_back(std::move(cond));
  node->children.push_back(std::move(body));

  if(match(ELSE)){
    if (check(IF)) {
      auto elifNode = parse_if();      
      node->children.push_back(std::move(elifNode));
    } else {
  
    consume(LCB, "expected '{' after ')' in else\n");
    auto elseBody = make_unique<Node>(n_else);

    while (!check(RCB) && !isAtEnd()) {
      auto s = parse_stmt();
      if (s)
        elseBody->children.push_back(std::move(s));
      else
        break;
    }

    consume(RCB, "expected '}' at the end of if\n");
    node->children.push_back(std::move(elseBody));
    }
  }
  return node;
}

// for (set i = 0; i < 10; ++i)

unique_ptr<Node> Parser::parse_for_loop(){
    next();
    if(check(LPRN)) consume(LPRN, "expected '(' after for loop\n");

    unique_ptr<Node> init = nullptr;
    if(check(SET)) init = parse_set();
    else if(!check(SEMIC)){
      auto expr = parseExpr();
      consume(SEMIC,"Expected ';' after condition after init in for loop\n");
      auto stmt = make_unique<Node>(n_expr_stmt);
      stmt->children.push_back(std::move(expr));
      init = std::move(stmt);
    } 
    else {
      next();
    }

    auto cond = parseExpr();
    consume(SEMIC,"Expected ';' after condition in for loop\n");

    auto inc = parseExpr();
    if(check(RPRN)) consume(RPRN, "expected ')' after condition in for loop\n");

    consume(LCB,"expected '{' after ')' in for loop\n" );

    auto body = make_unique<Node>(n_block);
    while(!check(RCB) && !isAtEnd()){
      auto s = parse_stmt();
      if(s) body->children.push_back(std::move(s));
      else break;
    }
    consume(RCB,"expected '}' at the end of for loop\n" );

    auto node = make_unique<Node>(n_for_loop);
    if (!init)
      init = make_unique<Node>(n_null);

    node->children.push_back(std::move(init));
    node->children.push_back(std::move(cond));
    node->children.push_back(std::move(inc));
    node->children.push_back(std::move(body));

    return node;
}

unique_ptr<Node> Parser::parse_break(){
  next();
  consume(SEMIC, "expected ';' after break");
  return make_unique<Node>(n_break);
}

unique_ptr<Node> Parser::parse_continue(){
  next();
  consume(SEMIC, "expected ';' after continue");
  return make_unique<Node>(n_continue);
}

std::unique_ptr<Node> Parser::parse_fn() {
  next(); 
  Token name = next();
  if (name.type != IDENT) throw std::runtime_error("Expected function name");

  auto node = std::make_unique<Node>(n_fn_dec);
  node->interner = INTERN(name.lexeme);

  consume(LPRN, "Expected '(' after fn name");
  
  if (!check(RPRN)) {
    do {
      Token param = next();
      if (param.type == IDENT) {
      auto pnode = std::make_unique<Node>(n_id);
      pnode->interner = INTERN(param.lexeme);
      node->children.push_back(std::move(pnode));
      } else {
          throw std::runtime_error("Expected parameter name");
      }
    } while (match(COMMA));
  }
  consume(RPRN, "Expected ')' after params");

  
  consume(LCB, "expected '{' to start function body");
  auto body = std::make_unique<Node>(n_block);
  while (!check(RCB) && !isAtEnd()) {
    auto s = parse_stmt();
    if (s) body->children.push_back(std::move(s));
    else break;
  }
  consume(RCB, "expected '}' at the end of function body");

  node->children.push_back(std::move(body));
  return node;
}


unique_ptr<Node> Parser::parse_return() {
  next();
  auto node = std::make_unique<Node>(n_return);
  if (!check(SEMIC)) {
    node->children.push_back(parseExpr());
  }
  consume(SEMIC, "Expected ';' after return");
  return node;
}

unique_ptr<Node> Parser::parse_struct(){
  next();
  Token name = next();
  if (name.type != IDENT) throw std::runtime_error("Expected struct name");
  auto node = std::make_unique<Node>(n_struct);
  node->interner = INTERN(name.lexeme);
  
  consume(LCB, "expected '{' to start struct body");

    while(!check(RCB) && !isAtEnd()) {
      Token field = next();
      if(field.type == IDENT){
      auto fnode = make_unique<Node>(n_id);
      fnode->interner = INTERN(field.lexeme);
      node->children.push_back(std::move(fnode));
      match(COMMA);
      }
    } 

  consume(RCB, "expected '}' at the end of the struct");
  return node;
}

unique_ptr<Node> Parser::parse_enum(){
  next();
  
  Token name = next();
  if (name.type != IDENT) throw runtime_error("Expected enum name");
  
  auto node = std::make_unique<Node>(n_enum);
  node->interner = INTERN(name.lexeme);

  consume(LCB, "expected '{' to start enum body");
  while(!check(RCB) && !isAtEnd()){
    Token variant = next();
     if (variant.type != IDENT) throw std::runtime_error("Expected enum name");
     auto vnode = make_unique<Node>(n_id);
     vnode->interner = INTERN(variant.lexeme);
     node->children.push_back(std::move(vnode));
     match(COMMA);
  }
  
  consume(RCB, "expected '}' at the end of the enum");
  return node;
}


unique_ptr<Node> Parser::parse_extern() {
  next(); 
  Token name = next();
  if (name.type != IDENT) throw std::runtime_error("extern: expected identifier");

  consume(LPRN, "extern: expected '('");

  // First argument must be string; but if we have 3 strings, it's (lib,sym,sig)
  Token first = next();
  if (first.type != STRLIT) throw std::runtime_error("extern: expected string");

  std::string a = first.lexeme, b, c;
  int count = 1;
  if (match(COMMA)) {
    Token second = next();
    if (second.type != STRLIT) throw std::runtime_error("extern: expected string");
    b = second.lexeme;
    count = 2;
    if (match(COMMA)) {
      Token third = next();
      if (third.type != STRLIT) throw std::runtime_error("extern: expected string");
      c = third.lexeme;
      count = 3;
    }
  }

  consume(RPRN, "extern: expected ')'");
  consume(SEMIC, "extern: expected ';'");

  auto node = std::make_unique<Node>(n_extern);
  node->interner = INTERN(name.lexeme);
  
  // children: [maybe lib, maybe sym, sig] as strings
  auto s1 = std::make_unique<Node>(n_str); s1->interner = INTERN(a); node->children.push_back(std::move(s1));
  if (count >= 2) { auto s2 = std::make_unique<Node>(n_str); s2->interner = INTERN(b); node->children.push_back(std::move(s2)); }
  if (count == 3) { auto s3 = std::make_unique<Node>(n_str); s3->interner = INTERN(c); node->children.push_back(std::move(s3)); }
  return node;
}


unique_ptr<Node> Parser::parse_import() {
  next(); 
  Token path = next();
  if (path.type != STRLIT)
    throw std::runtime_error("import expects a string literal path");
  consume(SEMIC, "Expected ';' after import");

  auto node = std::make_unique<Node>(n_import);
  node->interner = INTERN(path.lexeme); 
  return node;
}



unique_ptr<Node> Parser::parseExpr(int rbp) {
  Token t = next();
  unique_ptr<Node> left = nud(t);

  // while (!isAtEnd() && rbp < get_prec(peek().type)) {
  while(!isAtEnd()){
    TokenType tt = peek().type;
    int p = static_cast<int>(get_prec(tt));
    if (rbp >= p) break;
    Token op = next();
    left = led(op, std::move(left));
  }

  return left;
}

unique_ptr<Node> Parser::nud(const Token &t) {
  switch (t.type) {
  case STRLIT: {
    auto node = make_unique<Node>(n_str);
    node->interner = INTERN(t.lexeme);
    return node;
  }
  case IDENT: {
    if(check(LCB)){
      auto node = make_unique<Node>(n_struct_init);
      node->interner = INTERN(t.lexeme);

      consume(LCB, "expected '{' in struct literal");
      if(!check(RCB)){
        do {
        auto val = parseExpr();
        node->children.push_back(std::move(val));
        }while (match(COMMA));
      }
      consume(RCB, "expected '}' after struct literal");
      return node;
    }
    
    auto node = make_unique<Node>(n_id);
    node->interner = INTERN(t.lexeme);
    return node;
  }
  case NUMLIT: {
    auto node = make_unique<Node>(n_num);
    if(t.lexeme.find(".") != std::string::npos){
      node->lit.f64 = stod(t.lexeme);
      node->num_is_float = true;
      return node;
    }
    node->lit.i64 = stoll(t.lexeme);
    return node;
  }
  case LPRN: {
    unique_ptr<Node> inner = parseExpr();
    if (!match(RPRN))
      std::cerr << "expected ')' at: " << t.line << ":" << t.col
                << std::endl; 
    return inner;
  }

  case MINUS:
  case PLUS:
  case NOT:
  case INC:
  case DEC:
  case ADDR:
  case DEREF:
  case BITWISE_NOT: {
    auto node = make_unique<Node>(n_unary);
    node->op = t.type;
    node->children.push_back(parseExpr(lbp(t)));
    return node;
  }

  case LB: {
      auto n = make_unique<Node>(n_array);
      if(!check(RB)){
        do {
          n->children.push_back(parseExpr());
        } while (match(COMMA));
      }
      consume(RB, "expected ']' at end of array literal");
      return n;
    }
  
  default:
    std::cerr << "unexpected token: '" << t.lexeme << "' :" << t.line << ":"
              << t.col << std::endl;
    return nullptr;
  }
}

unique_ptr<Node> Parser::led(const Token &t, unique_ptr<Node> left) {
 switch(t.type){ 
  case PLUS:
  case MINUS:
  case STAR:
  case SLASH:
  case MOD:
  case ADDR:
  case EQEQ:
  case NOTEQ:
  case AND:
  case OR:
  case LST:
  case GRT:
  case LQ:
  case GQ:
  case POW:
  case MULEQ:
  case DIVEQ:
  case PLUSEQ:
  case MINUSEQ:
  case MODEQ:
  case BITWISE_OR:
  case BITWISE_XOR:
  case BITWISE_LEFT_SHIFT:
  case BITWISE_RIGHT_SHIFT: {
      auto n = make_unique<Node>(n_binary);
      n->op = t.type;
      n->children.push_back(std::move(left));
      n->children.push_back(parseExpr(lbp(t)));
      return n;
      }
  case EQ: {
         auto n = make_unique<Node>(n_assign);
         n->op = t.type;
         n->children.push_back(std::move(left));
         n->children.push_back(parseExpr(lbp(t) - 1));
         return n;
       }
  case LPRN: {
      auto call = std::make_unique<Node>(n_fn_call);
      call->children.push_back(std::move(left)); 

      if (!check(RPRN)) {
        do {
          call->children.push_back(parseExpr());
        } while (match(COMMA));
      }
      consume(RPRN, "Expected ')' after arguments");
      return call;
    }

   case INC:
   case DEC: {
       auto n = make_unique<Node>(n_unary);
       n->op = t.type;
       n->children.push_back(std::move(left));
       
       return n;
     }

   case QUES: {
       auto true_expr = parseExpr();
       consume(COLON, "Expected ':' in ternary operator");
       auto false_expr = parseExpr();

       auto n = make_unique<Node>(n_ternary);
       n->children.push_back(std::move(left));
       n->children.push_back(std::move(true_expr));
       n->children.push_back(std::move(false_expr));
       return n;
     }

   case LB: {
       auto n = make_unique<Node>(n_index);
       n->children.push_back(std::move(left));
       n->children.push_back(parseExpr());
       consume(RB, "expected ']'");
       return n;
     }

    case DOT: {
      auto n = make_unique<Node>(n_struct_field);
      n->children.push_back(std::move(left));

      Token field = next();
      if (field.type != IDENT) {
        throw std::runtime_error("Expected field name after '.'");
      }
      auto f = make_unique<Node>(n_id);
      f->interner = INTERN(field.lexeme);
      n->children.push_back(std::move(f));
      return n;
}
 
   default:
     std::cerr << "Unhandled infix operator: " << t.lexeme << "\n";
     return left;
    }
}

inline int Parser::lbp(const Token &t) { return (int)get_prec(t.type); }
