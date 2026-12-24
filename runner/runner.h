#ifndef RUNNER_H
#define RUNNER_H

#include <map>
#include <string>
#include <variant>
#include <vector>
#include "../parser/ast.h"
#include "../typeChecker/types.h"

// monostate means that the variable has no value yet
using Value = std::variant<std::monostate, int, float, bool>;

// Runs a program that has passed the type checker, and prints every step.
// It stops at the first problem that only shows while running, such as
// reading a variable that has no value yet.
class Runner{
    private:
    struct Variable{
        TypeTag type;
        Value value;
    };

    std::vector<std::string> lines; // the program text, to show each step
    std::map<std::string, std::string> startValues; // given by the person, name to text
    std::map<std::string, bool> isStartValueUsed;
    std::map<std::string, Variable> variables; // of the current control block
    size_t effectColumn = 0; // where the second column starts, so that it fits the program
    int depth = 0; // how many ifs we are inside, to indent the steps

    void printStep(int line, const std::string& effect);
    void fail(int line, const std::string& message);
    Value startValueFor(const std::string& name, TypeTag type, int line);

    void runStatement(const StatementNode* statement);
    void runVarDecl(const VarDeclNode* decl);
    void runAssignment(const AssignmentNode* assign);
    void runIf(const IfNode* node);

    Value evaluate(const ExpressionNode* expression);
    Value evaluate(const FactorNode* factor);

    public:
    Runner(const std::string& source, const std::map<std::string, std::string>& startValues);
    // throws std::runtime_error with a clear message if it has to stop
    void run(const ProgramNode* program);
};

#endif // RUNNER_H
