CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -O2 -g
INC     := -Iinclude
TARGET  := niflang

SRCDIR  := src
OBJDIR  := build

SRCS := $(SRCDIR)/main.c \
        $(SRCDIR)/core/arena.c \
        $(SRCDIR)/core/intern.c \
        $(SRCDIR)/core/error.c \
        $(SRCDIR)/ast/ast.c \
        $(SRCDIR)/ast/json.c \
        $(SRCDIR)/frontend/lexer.c \
        $(SRCDIR)/frontend/parser.c \
        $(SRCDIR)/codegen/c_backend.c \
        $(SRCDIR)/codegen/x64_backend.c \
        $(SRCDIR)/codegen/ir_backend.c

OBJS := $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SRCS))

.PHONY: all clean test run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(INC) -o $@ $^

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INC) -c -o $@ $<

clean:
	rm -rf $(OBJDIR) $(TARGET)

test: $(TARGET)
	@echo "=== Token test ==="
	./$(TARGET) tokens examples/hello.nf || true
	@echo ""
	@echo "=== AST test ==="
	./$(TARGET) ast examples/hello.nf --json || true
	@echo ""
	@echo "=== Compile test ==="
	./$(TARGET) compile examples/hello.nf -o build/test_output.c && cat build/test_output.c || true

run: $(TARGET)
	./$(TARGET) run examples/hello.nf
