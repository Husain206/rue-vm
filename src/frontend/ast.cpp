#include "ast.h"
#include <iostream>
#include "parser.h"

void printIndent(int indent){
  for(int i{0}; i < indent; i++)
    cout << "   ";
}

void Parser::printAST(const Node *node, int indent){
  if(!node) return;
  printIndent(indent);
  switch (node->type) {
    case n_null:
      std::cout << "Null(" << ids->view(node->interner) << ")\n"; break;
    case n_num:
      std::cout << "Num(" << ids->view(node->interner) << ")\n"; break;
    case n_str:
      std::cout << "Str(\"" << ids->view(node->interner) << "\")\n"; break;
    case n_id:
      std::cout << "Ident(" << ids->view(node->interner) << ")\n"; break;
    case n_unary:
      std::cout << "Unary(" << ids->view(node->interner) << ")\n";
      if (!node->children.empty()) printAST(node->children[0].get(), indent + 1);
      break;
    case n_binary:
      std::cout << "Binary(" << ids->view(node->interner) << ")\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_assign:
      std::cout << "Assign(=)\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_set:
      std::cout << "SetStmt\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_print:
      std::cout << "PrintStmt\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_input:
      std::cout << "InputStmt\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_array:
      cout << "array\n";
      for(auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_index:
      cout << "index\n";
      for(auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_ala:
      std::cout << "alaStmt\n";
      printIndent(indent+1);
      std::cout << "Cond\n";
      for(auto &c : node->children) printAST(c.get(), indent + 2);
      break;
    case n_break:
      std::cout << "BreakStmt\n";
      break;
    case n_continue:
      std::cout << "ContinueStmt\n";
      break;
    case n_if:
      std::cout << "IfStmt\n";
      printIndent(indent+1);
      std::cout << "Cond\n";
      for (auto &c : node->children) printAST(c.get(), indent + 2);
      break;
    case n_else:
      std::cout << "Else\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_for_loop:
      std::cout << "ForStmt\n";
      printIndent(indent+1);
      std::cout << "Cond\n";
      for (auto &c : node->children) printAST(c.get(), indent + 2);
      break;
    case n_block:
      std::cout << "Block\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_expr_stmt:
      std::cout << "ExprStmt\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_fn_dec:
      std::cout << "FnDecl(" << ids->view(node->interner) << ")\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_return:
      std::cout << "ReturnStmt\n";
      if (!node->children.empty()) printAST(node->children[0].get(), indent + 1);
      break;
    case n_fn_call:
      std::cout << "Call(" << ids->view(node->interner) << ")\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
    case n_struct:
      std::cout << "struct(" << ids->view(node->interner) << ")\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
        case n_struct_init:
      std::cout << "struct init: " << ids->view(node->interner) << "\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
        case n_struct_field:
      std::cout << "struct feild: " << ids->view(node->interner) << "\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;
        case n_method:
      std::cout << "method(" << ids->view(node->interner) << ")\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;

        case n_enum:
      std::cout << "enum(" << ids->view(node->interner) << ")\n";
      for (auto &c : node->children) printAST(c.get(), indent + 1);
      break;

        case n_extern:
      std::cout << "extern(" << ids->view(node->interner) << ")\n";
      for(auto &c : node->children) printAST(c.get(), indent + 1);
      break;

        case n_import:
      std::cout << "import(" << ids->view(node->interner) << ")\n";
      for(auto& c : node->children) printAST(c.get(), indent + 1);
      break;          

    case n_ternary:
      cout << "ternary\n";
      for (auto &c : node->children) {
           printAST(c.get(), indent + 1);      
      }
      break;       
  }
}

