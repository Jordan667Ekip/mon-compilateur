# Mon Compilateur — Projet 3 : Boucles et Tableaux

Compilateur d'un langage algorithmique en français centré sur les **déclarations de variables et de tableaux 1D**, les **entrées/sorties (`Lire`, `Ecrire`)**, les **expressions arithmétiques, relationnelles et logiques** et les **trois structures itératives (`Pour`, `TantQue`, `Repeter`)**.

## Arborescence du projet

- `docs/grammaire.txt` : Grammaire formelle $G = (N, T, P, S)$ de référence.
- `docs/analyse_syntaxique_theorique.md` : **Livrable Tâche 04** (étude des productions BNF/EBNF, priorités et associativités, vérification LALR(1), exemples complets d'analyses syntaxiques et d'AST).
- `docs/explication_complete_travail.md` : **Guide explicatif détaillé** du projet (architecture de bout en bout, rôle de chaque fichier, fonctionnement interne de `src/parser.y` et questions/réponses de soutenance).
- `src/lexer.l` & `src/tokens.h` : Analyseur lexical Flex unifié avec Bison (support `LF` Linux, `CRLF` Windows, BOM UTF-8 et mots-clés accentués).
- `src/parser.y` : **Livrable Tâche 05** — Analyseur syntaxique Bison (`%start programme`, **0 conflit Shift/Reduce, 0 conflit Reduce/Reduce**).
- `src/ast.h` & `src/ast.c` : Arbre Syntaxique Abstrait (construction, affichage structuré `--ast` et libération mémoire).
- `src/main.c` : Pilote en ligne de commande de l'analyseur syntaxique.
- `tests/valides/` & `tests/invalides/` : Suite complète de validation syntaxique et lexicale.
- `tests/run_tests.py` : Banc de test automatisé multi-plateforme (Linux / macOS / WSL / Windows).
- `tests/test_lexer.c` : Pilote unitaire de test lexical.

## Compilation et tests sous Linux / macOS / WSL

Prérequis standard : `gcc`, `flex`, `bison`, `make` (et optionnellement `python3` pour les assertions détaillées sur l'AST).

```bash
make              # Compile l'analyseur syntaxique ./compilateur
make test_lexer   # Compile le testeur lexical ./test_lexer
make test         # Exécute toute la batterie de tests valides, invalides et AST
make clean        # Supprime les fichiers générés
```

## Compilation et tests sous Windows (MinGW + WinFlexBison / MSYS2)

Avec `mingw32-make` (détection automatique `OS=Windows_NT` dans le `Makefile`) :
```powershell
mingw32-make
mingw32-make test
mingw32-make clean
```

Ou directement sans `make` :
```powershell
win_bison -d -v -o parser.tab.c src/parser.y
win_flex -o lex.yy.c src/lexer.l
gcc -std=c99 -Wall -Wextra -Isrc -I. -o compilateur.exe parser.tab.c lex.yy.c src/ast.c src/main.c
gcc -std=c99 -Wall -Wextra -Isrc -I. -DLEXER_STANDALONE -o test_lexer.exe lex.yy.c tests/test_lexer.c
python tests/run_tests.py --bin compilateur.exe --lexer test_lexer.exe
```

## Exécution sur un programme `.algo`

```bash
./compilateur tests/valides/08_algorithme_complet_tableaux.algo
./compilateur --ast tests/valides/07_priorites_logiques_et_paren.algo
```

