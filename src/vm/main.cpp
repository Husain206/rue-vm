#include <fstream>
#include <iostream>
#include <string>

#include "../frontend/lexer.h"
#include "../frontend/parser.h"
#include "../frontend/ast.h"

#include "disassemble.h"
#include "vm.h"
#include "compiler.h"
#include "../interner/interner.h"
// #include "rasm.h"

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cerr << "usage: rue <file.rue>\n";
    return 1;
  }

  std::string fname = argv[argc-1];
  if (fname.size() < 4 || fname.substr(fname.size() - 4) != ".rue") {
    std::cerr << "file extension must end with '.rue'\n";
    return 1;
  }

  std::ifstream file(fname);
  if (!file.is_open()) {
    std::cerr << "\033[31mError:\033[0m Could not open file '" << fname << "'\n";
    return 1;
  }

  std::ostringstream buf;
  buf << file.rdbuf();
  std::string src = buf.str();



  interner_id interner;

  Lexer lex;
  auto tokens = lex.tokenize(src);

  Parser parser;
  parser.current = 0;
  parser.tokens = tokens;
  parser.ids = &interner;
  auto ast = parser.parse();

  Chunk chunk;
  Compiler compiler;
  compiler.chunk = &chunk;

  compiler.emit_program(ast.get());


  std::cout << "\n==== BYTECODE DISASSEMBLY ====\n\n";
  disassemble_chunk(chunk, &interner);

  std::cout << "\n==== RUN ====\n";

  VM vm;
  vm.ids = &interner;

  vm.run(chunk);
  std::cout << "\n";

  return 0;
}
