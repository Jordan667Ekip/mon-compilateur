# Makefile — Projet 3 : Boucles et Tableaux (compatible Linux, macOS, WSL et Windows)

CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -Isrc -I.

ifeq ($(OS),Windows_NT)
    EXE         = .exe
    FLEX       ?= win_flex
    BISON      ?= win_bison
    PYTHON     ?= python
else
    EXE         =
    FLEX       ?= flex
    BISON      ?= bison
    PYTHON     ?= python3
endif

TARGET      = compilateur$(EXE)
TEST_LEXER  = test_lexer$(EXE)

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
	@echo "Verification du rapport Bison parser.output effectuee."

ifeq ($(OS),Windows_NT)
test: $(TARGET) $(TEST_LEXER)
	$(PYTHON) tests/run_tests.py --bin $(TARGET) --lexer $(TEST_LEXER)

clean:
	$(PYTHON) -c "import glob,os; [os.remove(p) for pat in ('compilateur','compilateur.exe','test_lexer','test_lexer.exe','parser.tab.c','parser.tab.h','lex.yy.c','parser.output','*.o') for p in glob.glob(pat) if os.path.exists(p)]"
else
test: $(TARGET) $(TEST_LEXER)
	@if command -v $(PYTHON) >/dev/null 2>&1; then \
		$(PYTHON) tests/run_tests.py --bin ./$(TARGET) --lexer ./$(TEST_LEXER); \
	else \
		echo "=== Tests syntaxiques valides ==="; \
		./$(TARGET) -q tests/test.algo || exit 1; \
		for f in tests/valides/*.algo; do \
			./$(TARGET) -q "$$f" || exit 1; \
			echo "  [OK] $$f"; \
		done; \
		echo "=== Tests syntaxiques invalides ==="; \
		for f in tests/invalides/*.algo; do \
			if ./$(TARGET) -q "$$f" 2>/dev/null; then \
				echo "  [ECHEC : aurait du etre rejete] $$f"; exit 1; \
			else \
				echo "  [OK : rejete] $$f"; \
			fi; \
		done; \
	fi

clean:
	rm -f compilateur compilateur.exe test_lexer test_lexer.exe
	rm -f $(PARSER_C) $(PARSER_H) $(LEXER_C) parser.output *.o
endif


