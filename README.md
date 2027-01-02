# Mon Compilateur — Projet 3 : Boucles et Tableaux

Compilateur d'un langage algorithmique en français centré sur les **déclarations de variables et de tableaux 1D**, les **entrées/sorties (`Lire`, `Ecrire`)**, les **expressions arithmétiques, relationnelles et logiques** et les **trois structures itératives (`Pour`, `TantQue`, `Repeter`)**.

## Arborescence du projet

- `docs/grammaire.txt` : Grammaire formelle $G = (N, T, P, S)$ de référence.
- `docs/analyse_syntaxique_theorique.md` : **Livrable Tâche 04** (étude des productions BNF/EBNF, priorités et associativités, vérification LALR(1), exemples complets d'analyses syntaxiques et d'AST).
- `src/lexer.l` & `src/tokens.h` : Analyseur lexical Flex unifié avec Bison.
- `src/parser.y` : **Livrable Tâche 05** — Analyseur syntaxique Bison (`%start programme`, 0 conflit Shift/Reduce, 0 conflit Reduce/Reduce).
- `src/ast.h` & `src/ast.c` : Arbre Syntaxique Abstrait (construction, affichage structuré `--ast` et libération mémoire).
- `src/main.c` : Pilote en ligne de commande de l'analyseur syntaxique.
- `tests/valides/` & `tests/invalides/` : Suite complète de validation syntaxique couvrant la check-list de `grammaire.txt`.
- `tests/test_lexer.c` : Pilote unitaire de test lexical.

## Compilation et utilisation

### Sous Linux / macOS / MSYS2
```bash
make            # Compile l'analyseur syntaxique ./compilateur
make test       # Exécute tous les tests valides et invalides
make test_lexer # Compile le testeur lexical unitaire ./test_lexer
```

### Exécution sur un programme `.algo`
```bash
./compilateur tests/valides/07_programme_complet.algo
./compilateur --ast tests/valides/06_priorites_expressions.algo
```
