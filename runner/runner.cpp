#include "runner.h"
#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>

// the text of a line, without the spaces around it and without a comment
static std::string clean(std::string text){
    text = text.substr(0, text.find('#'));
    size_t first = text.find_first_not_of(" \t\r");
    if(first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

Runner::Runner(const std::string& source, const std::map<std::string, std::string>& startValues){
    std::stringstream text(source);
    std::string line;
    while(std::getline(text, line)){
        lines.push_back(line);
        size_t indent = line.find_first_not_of(" \t");
        if(indent != std::string::npos) effectColumn = std::max(effectColumn, 6 + indent / 2 + clean(line).size());
    }
    effectColumn = std::min<size_t>(effectColumn, 40);
    this->startValues = startValues;
}

// The shortest text that reads back as the same number, so 0.1 is not shown as 0.100000001
static std::string showFloat(float number){
    std::string text;
    for(int digits = 6; digits <= 9; digits++){
        std::ostringstream out;
        out.precision(digits);
        out << number;
        text = out.str();
        if(std::strtof(text.c_str(), nullptr) == number) break;
    }
    return text;
}

static std::string show(const Value& value){
    if(std::holds_alternative<int>(value)) return std::to_string(std::get<int>(value));
    if(std::holds_alternative<float>(value)) return showFloat(std::get<float>(value));
    if(std::holds_alternative<bool>(value)) return std::get<bool>(value) ? "true" : "false";
    return "no value";
}

void Runner::printStep(int line, const std::string& effect){
    std::string text = line >= 1 && line <= (int)lines.size() ? clean(lines[line-1]) : "";
    std::string number = std::to_string(line);
    std::string row = std::string(number.size() < 4 ? 4 - number.size() : 0, ' ') + number + "  " + std::string(2 * depth, ' ') + text;
    if(row.size() < effectColumn) row += std::string(effectColumn - row.size(), ' ');
    std::cout << row << "  " << effect << "\n";
}

void Runner::fail(int line, const std::string& message){
    throw std::runtime_error("Line " + std::to_string(line) + ": " + message);
}

// Turns text such as 80.5 or true into a value of the right type
Value Runner::startValueFor(const std::string& name, TypeTag type, int line){
    auto given = startValues.find(name);
    if(given == startValues.end()) return std::monostate{};
    isStartValueUsed[name] = true;
    const std::string& text = given->second;
    if(type == TypeTag::TYPE_BOOL){
        if(text == "true") return true;
        if(text == "false") return false;
    }
    else{
        char* end;
        double number = std::strtod(text.c_str(), &end);
        bool isNumber = !text.empty() && *end == '\0' && std::isfinite(number);
        if(isNumber && type == TypeTag::TYPE_FLOAT && std::fabs(number) <= FLT_MAX) return (float)number;
        if(isNumber && type == TypeTag::TYPE_INT && number == std::floor(number) && std::fabs(number) <= INT_MAX) return (int)number;
    }
    fail(line, "'" + text + "' is not a value for '" + name + "', which is of type " + typeTagToString(type));
    return std::monostate{};
}

static float asFloat(const Value& value){
    return std::holds_alternative<int>(value) ? (float)std::get<int>(value) : std::get<float>(value);
}

Value Runner::evaluate(const FactorNode* factor){
    if(auto name = dynamic_cast<const IdentifierNode*>(factor)){
        const Value& value = variables.at(name->identifier).value;
        if(std::holds_alternative<std::monostate>(value)) fail(name->line, "'" + name->identifier + "' is read before it has a value");
        return value;
    }
    if(auto literal = dynamic_cast<const LiteralNode*>(factor)) return literal->literalValue;
    return evaluate(dynamic_cast<const ParenExpressionNode*>(factor)->expression.get());
}

Value Runner::evaluate(const ExpressionNode* expression){
    Value left = evaluate(expression->left->factor.get());
    if(!expression->right) return left;
    Value right = evaluate(expression->right->factor.get());
    bool isMinus = expression->op == TokenType::SYM_MINUS;

    // the type checker made sure that both sides are numbers
    if(std::holds_alternative<int>(left) && std::holds_alternative<int>(right)){
        long long a = std::get<int>(left), b = std::get<int>(right);
        long long result = isMinus ? a - b : a + b;
        if(result > INT_MAX || result < INT_MIN) fail(expression->line, std::to_string(result) + " does not fit in an int");
        return (int)result;
    }
    float a = asFloat(left), b = asFloat(right);
    float result = isMinus ? a - b : a + b;
    if(!std::isfinite(result)) fail(expression->line, "the result does not fit in a float");
    return result;
}

static TypeTag typeOf(const VarDeclNode* decl){
    switch(decl->type){
        case TokenType::INT_TYPE: return TypeTag::TYPE_INT;
        case TokenType::FLOAT_TYPE: return TypeTag::TYPE_FLOAT;
        default: return TypeTag::TYPE_BOOL;
    }
}

void Runner::runVarDecl(const VarDeclNode* decl){
    printStep(decl->line, decl->identifier + ": " + show(variables.at(decl->identifier).value));
}

void Runner::runAssignment(const AssignmentNode* assign){
    Value value = evaluate(assign->expression.get());
    Variable& variable = variables.at(assign->identifier);
    if(variable.type == TypeTag::TYPE_FLOAT) value = asFloat(value);
    std::string before = show(variable.value);
    variable.value = value;
    printStep(assign->line, assign->identifier + ": " + before + " -> " + show(value));
}

void Runner::runIf(const IfNode* node){
    const ConditionNode* condition = node->condition.get();
    Value left = evaluate(condition->left.get()), right = evaluate(condition->right.get());
    bool isBool = std::holds_alternative<bool>(left);
    bool isGreater = condition->comparisonOp == TokenType::SYM_GREATER;
    bool isTrue;
    if(isBool) isTrue = std::get<bool>(left) == std::get<bool>(right);
    else if(std::holds_alternative<int>(left) && std::holds_alternative<int>(right)){
        isTrue = isGreater ? std::get<int>(left) > std::get<int>(right) : std::get<int>(left) == std::get<int>(right);
    }
    else isTrue = isGreater ? asFloat(left) > asFloat(right) : asFloat(left) == asFloat(right);

    printStep(node->line, show(left) + (isGreater ? " > " : " == ") + show(right) + (isTrue ? " is true" : " is false, so the block is skipped"));
    if(!isTrue) return;
    depth++;
    for(const auto& statement : node->statements) runStatement(statement.get());
    depth--;
}

void Runner::runStatement(const StatementNode* statement){
    if(auto decl = dynamic_cast<const VarDeclNode*>(statement)) runVarDecl(decl);
    else if(auto assign = dynamic_cast<const AssignmentNode*>(statement)) runAssignment(assign);
    else if(auto node = dynamic_cast<const IfNode*>(statement)) runIf(node);
}

// The type checker treats a variable as declared from its line onwards, even when the
// declaration is inside an if that is skipped. So every variable is made known first
static void declareAll(const std::vector<std::unique_ptr<StatementNode>>& statements, std::vector<const VarDeclNode*>& found){
    for(const auto& statement : statements){
        if(auto decl = dynamic_cast<const VarDeclNode*>(statement.get())) found.push_back(decl);
        else if(auto node = dynamic_cast<const IfNode*>(statement.get())) declareAll(node->statements, found);
    }
}

void Runner::run(const ProgramNode* program){
    for(const auto& control : program->controlBlocks){
        std::cout << "\ncontrol " << control->name << "\n";
        variables.clear();
        std::vector<const VarDeclNode*> declarations;
        declareAll(control->statements, declarations);
        for(auto decl : declarations){
            variables[decl->identifier] = {typeOf(decl), startValueFor(decl->identifier, typeOf(decl), decl->line)};
        }

        for(const auto& statement : control->statements) runStatement(statement.get());

        std::cout << "  At the end:";
        for(auto decl : declarations) std::cout << " " << decl->identifier << " = " << show(variables.at(decl->identifier).value) << (decl == declarations.back() ? "" : ",");
        std::cout << "\n";
    }
    for(const auto& given : startValues){
        if(!isStartValueUsed[given.first]) throw std::runtime_error("'" + given.first + "' is not declared in any control block");
    }
}
