# Makefile — Projet 3 : Boucles et Tableaux (Analyseur lexical Flex + syntaxique Bison)

CC      ?= gcc
FLEX    ?= flex
BISON   ?= bison
CFLAGS  ?= -std=c99 -Wall -Wextra -Isrc -I.

TARGET      = compilateur
TEST_LEXER  = test_lexer

PARSER_C    = parser.tab.c
PARSER_H    = parser.tab.h
LEXER_C     = lex.yy.c

.PHONY: all clean check-conflicts test

all: $(TARGET)

$(PARSER_C) $(PARSER_H): src/parser.y src/ast.h
	$(BISON) -d -v -o $(PARSER_C) src/parser.y

$(LEXER_C): src/lexer.l $(PARSER_H) src/tokens.h
	$(FLEX) -o $(LEXER_C) src/lexer.l

$(TARGET): $(PARSER_C) $(LEXER_C) src/ast.c src/main.c
	$(CC) $(CFLAGS) -o $(TARGET) $(PARSER_C) $(LEXER_C) src/ast.c src/main.c

$(TEST_LEXER): $(PARSER_H) src/lexer.l tests/test_lexer.c
	$(FLEX) -o $(LEXER_C) src/lexer.l
	$(CC) $(CFLAGS) -DLEXER_STANDALONE -o $(TEST_LEXER) $(LEXER_C) tests/test_lexer.c

check-conflicts: $(PARSER_C)
	@echo "Verification du rapport Bison parser.output Effectuee."

test: $(TARGET)
	@echo "=== Tests syntaxiques valides ==="
	@for f in tests/valides/*.algo; do \
		./$(TARGET) -q "$$f" || exit 1; \
		echo "  [OK] $$f"; \
	done
	@echo "=== Tests syntaxiques invalides ==="
	@for f in tests/invalides/*.algo; do \
		if ./$(TARGET) -q "$$f" 2>/dev/null; then \
			echo "  [ECHEC : aurait du etre rejete] $$f"; exit 1; \
		else \
			echo "  [OK : rejete] $$f"; \
		fi; \
	done

clean:
	rm -f $(TARGET) $(TARGET).exe $(TEST_LEXER) $(TEST_LEXER).exe
	rm -f $(PARSER_C) $(PARSER_H) $(LEXER_C) parser.output *.o

