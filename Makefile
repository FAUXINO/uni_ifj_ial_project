# Projekt: Implementace překladače imperativního jazyka IFJ26
# Autor: Jan Blaška (xblaskj00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g
TARGET = ifj26

SRCS = src/main.c src/scanner.c src/parser.c src/codegen.c src/token_array.c src/zasobnik.c src/ast.c src/error.c src/expression.c src/semantic.c src/symtable.c src/hashtable.c
OBJS = $(SRCS:.c=.o)

.PHONY: build all check build-check test clean

# Výchozí cíl pro hodnocení a překlad na serveru Merlin (pouze překlad)
build: $(TARGET)

all: build

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Cíle pro statickou analýzu kódu (spouštějí se lokálně)
check:
	cppcheck --enable=warning,style,performance,portability --error-exitcode=1 $(SRCS)
	clang-tidy $(SRCS) -- $(CFLAGS)

build-check: check build

# Cíl pro spuštění automatických testů
test: build
	@echo "Testovaci skript zatim neni pripojen."

clean:
	rm -f $(OBJS) $(TARGET)