#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

#include "lexer/lexer.h"
#include "parser/parser.h"
#include "parser/ast.h"
#include "parser/astPrinter/astPrinter.h"
#include "lexer/symbol_table_printer/symbol_table_printer.h"
#include "typeChecker/typechecker.h"
#include "runner/runner.h"

static int showUsage(const std::string& program){
    std::cerr << "Usage: " << program << " <file> <option>\n"
              << "  -s                  show the tokens\n"
              << "  -p                  show the syntax tree\n"
              << "  -t                  check the types\n"
              << "  -r [name=value...]  run it step by step, with these starting values\n";
    return 1;
}

static void printErrors(const std::string& title, const std::vector<std::string>& errors){
    std::cerr << title << "\n";
    for(const auto& error : errors) std::cerr << "  " << error << "\n";
}

static int runOption(const std::string& input, const std::string& option, const std::map<std::string, std::string>& startValues){
    if(option == "-s"){
        printTokens(input);
        return 0;
    }

    Lexer lexer(input);
    Parser parser(lexer);
    auto program = parser.parseProgram();
    if(!lexer.getErrors().empty() || !parser.getErrors().empty()){
        // a character that the lexer does not know also confuses the parser, so show the lexer's message alone
        printErrors("Syntax errors:", lexer.getErrors().empty() ? parser.getErrors() : lexer.getErrors());
        return 1;
    }
    if(option == "-p"){
        printProgram(program.get());
        return 0;
    }

    TypeChecker checker;
    if(!checker.checkProgram(program.get())){
        printErrors("Type errors:", checker.getErrors());
        return 1;
    }
    if(option == "-t") std::cout << "The type check passed.\n";
    else Runner(input, startValues).run(program.get());
    return 0;
}

int main(int argc, char* argv[]){
    std::string option = argc >= 3 ? argv[2] : "";
    bool isRun = option == "-r";
    if((option != "-s" && option != "-p" && option != "-t" && !isRun) || (argc > 3 && !isRun)) return showUsage(argv[0]);

    std::map<std::string, std::string> startValues;
    for(int i = 3; i < argc; i++){
        std::string text = argv[i];
        size_t equals = text.find('=');
        if(equals == std::string::npos || equals == 0) return showUsage(argv[0]);
        startValues[text.substr(0, equals)] = text.substr(equals + 1);
    }

    std::ifstream file(argv[1]);
    if(!file){
        std::cerr << "File not found: " << argv[1] << "\n";
        return 1;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();

    try{
        return runOption(buffer.str(), option, startValues);
    }
    catch(const std::exception& e){
        std::cout.flush();
        std::cerr << "Stopped. " << e.what() << "\n";
        return 1;
    }
}
