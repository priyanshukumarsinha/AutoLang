SRC_DIR = .
LEXER_DIR = lexer
PARSER_DIR = parser
BUILD_DIR = build
AST_PRINTER_DIR = parser/astPrinter
SYMBOL_TABLE_PRINTER_DIR = lexer/symbol_table_printer
TYPE_CHECKER_DIR = typeChecker

SRCS = $(SRC_DIR)/main.cpp \
	   $(LEXER_DIR)/lexer.cpp \
	   $(PARSER_DIR)/parser.cpp \
	   $(AST_PRINTER_DIR)/astPrinter.cpp \
	   $(TYPE_CHECKER_DIR)/typechecker.cpp \
	   runner/runner.cpp \
	   $(SYMBOL_TABLE_PRINTER_DIR)/symbol_table_printer.cpp 

OBJS := $(SRCS:%.cpp=$(BUILD_DIR)/%.o)

TARGET = $(BUILD_DIR)/autolang

CXX := g++
CXXFLAGS := -I. -Wall -Werror -std=c++17
# CXXFLAGS := -I. -std=c++17

all: $(TARGET)

# Build Executable
$(TARGET): $(OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) -o $@ $^

# Generic rule to compile any .cpp file into build folder
# The compiler (g++ -c) will automatically parse #include directives in the source and header files.
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

# Build, then check the sample programs in tests/
test: $(TARGET)
	@python3 tests/run.py

.PHONY: all clean test
