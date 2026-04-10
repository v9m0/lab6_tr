#include <any>
#include <fstream>
#include <iostream>
#include <sstream>

#include "ClassInterpreter.h"
#include "antlr4-runtime.h"
#include "generated/ClassLangLexer.h"
#include "generated/ClassLangParser.h"

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: main <file>" << std::endl;
    return 1;
  }

  std::ifstream file(argv[1]);
  if (!file.is_open()) {
    std::cerr << "Error: cannot open file " << argv[1] << std::endl;
    return 1;
  }

  std::stringstream buffer;
  buffer << file.rdbuf();

  antlr4::ANTLRInputStream inputStream(buffer.str());
  ClassLangLexer lexer(&inputStream);
  antlr4::CommonTokenStream tokens(&lexer);
  ClassLangParser parser(&tokens);

  ClassLangParser::ProgramContext *tree = parser.program();
  if (parser.getNumberOfSyntaxErrors() > 0) {
    std::cerr << "Parsing failed with "
              << parser.getNumberOfSyntaxErrors()
              << " syntax error(s)." << std::endl;
    return 1;
  }

  std::cout << "=== PARSE TREE ===\n";
  std::cout << tree->toStringTree(&parser) << "\n";

  try {
    ClassInterpreter interpreter;
    auto classInfo = std::any_cast<ClassInterpreter::ClassInfo>(interpreter.visit(tree));
    interpreter.validate(classInfo);

    std::cout << "\n=== AST ===\n";
    interpreter.printAst(classInfo, std::cout);

    std::cout << "\n=== SYMBOL TABLE ===\n";
    interpreter.printSymbolTable(classInfo, std::cout);
  } catch (const std::exception &error) {
    std::cerr << error.what() << std::endl;
    return 1;
  }

  return 0;
}
