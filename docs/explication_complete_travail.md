# Guide Explicatif Complet de Votre Travail — Tâches 04 & 05

**Projet 3 : Compilateur d'un langage algorithmique (Boucles et Tableaux)**  
**Branche Git : `dev_KAMGAx86` — Auteur : TCHOUKA KAMGA DAVY KARIM**

Ce document a été rédigé pour vous permettre de **maîtriser à 100 % chaque détail théorique et technique** de tout ce qui se trouve sur votre branche `dev_KAMGAx86` : le rôle de votre mission, l'architecture complète Flex + Bison + AST, l'utilité précise de chaque fichier créé ou adapté, le fonctionnement interne ligne par ligne de `src/parser.y`, ainsi que les réponses aux questions types de soutenance.

---

## Table des matières

1. [En quoi consistait exactement votre travail ?](#1-en-quoi-consistait-exactement-votre-travail-)
2. [Architecture globale : comment fonctionne le compilateur de bout en bout ?](#2-architecture-globale--comment-fonctionne-le-compilateur-de-bout-en-bout-)
3. [Explication détaillée fichier par fichier](#3-explication-détaillée-fichier-par-fichier)
4. [Comprendre `src/parser.y` dans les moindres détails (Bison de A à Z)](#4-comprendre-srcparsery-dans-les-moindres-détails-bison-de-a-à-z)
5. [Comprendre l'intégration entre Flex (`src/lexer.l`) et Bison (`src/parser.y`)](#5-comprendre-lintégration-entre-flex-srclexerl-et-bison-srcparsery)
6. [Comment votre AST sert de socle aux tâches suivantes (06, 07 et 08)](#6-comment-votre-ast-sert-de-socle-aux-tâches-suivantes-06-07-et-08)
7. [Guide de démonstration (Linux & Windows) et Questions/Réponses de soutenance](#7-guide-de-démonstration-linux--windows-et-questionsréponses-de-soutenance)

---

## 1. En quoi consistait exactement votre travail ?

Dans la répartition officielle de l'équipe de 10 membres (Projet 3 consacré aux **boucles `Pour` / `TantQue` / `Repeter`** et aux **tableaux statiques 1D**), vous couvrez l'ensemble du **pôle d'analyse syntaxique** :

### 1.1. Tâche 04 — Analyse syntaxique théorique
- **Objectif** : Étudier formellement la grammaire `G = (N, T, P, S)` fournie dans `docs/grammaire.txt`, expliquer le sens de chaque règle BNF et son équivalent EBNF, justifier la hiérarchie des priorités et associativités des opérateurs, vérifier mathématiquement l'appartenance à la classe **LALR(1)**, identifier la frontière entre syntaxe et sémantique, et dérouler des **exemples complets d'analyses syntaxiques** (arbres de dérivation, trace de pile Décalage/Réduction, diagnostics d'erreurs).
- **Livrables** : `docs/grammaire.txt` et `docs/analyse_syntaxique_theorique.md`.

### 1.2. Tâche 05 — Programmation avec Bison (analyseur syntaxique fonctionnel)
- **Objectif** : Traduire fidèlement les 26 non-terminaux et les 46 terminaux de `docs/grammaire.txt` en un fichier Bison `src/parser.y` **sans aucun conflit** (`0` conflit Shift/Reduce, `0` conflit Reduce/Reduce), y associer des **actions sémantiques en C** construisant un **Arbre Syntaxique Abstrait (AST)** propre et sans fuite mémoire, l'unifier avec l'analyseur lexical Flex (`src/lexer.l` issu de `dev_Armel`) et valider le tout par une batterie exhaustive de tests sous **Windows et Linux**.
- **Livrables** : `src/parser.y`, `src/ast.h`, `src/ast.c`, `src/main.c`, adaptation `src/tokens.h` & `src/lexer.l`, `Makefile` multi-plateforme et suite de tests `tests/`.

---

## 2. Architecture globale : comment fonctionne le compilateur de bout en bout ?

Lorsqu'on exécute `./compilateur mon_programme.algo` (ou `./compilateur --ast mon_programme.algo`), le flux de données traverse **4 étages** :

```text
  Fichier source (.algo) : suite brute de caractères ("Algorithme Test ...")
           │
           ▼
  ┌─────────────────────────────────────────────────────────────────────┐
  │ 1. ANALYSEUR LEXICAL — Flex (src/lexer.l -> lex.yy.c)               │
  │    Découpe le texte en jetons (tokens) via la fonction yylex().     │
  │    • Retourne le code du terminal (ex: ALGORITHME, IDENTIFIANT...)  │
  │    • Remplit yylval avec la valeur associée (nom, entier, réel...)  │
  │    • Met à jour yylineno (numéro de ligne courant)                  │
  └─────────────────────────────────────────────────────────────────────┘
           │  flux de jetons (code token + valeur yylval)
           ▼
  ┌─────────────────────────────────────────────────────────────────────┐
  │ 2. CONTRAT PARTAGÉ — En-tête Bison (parser.tab.h via src/tokens.h)  │
  │    Généré automatiquement par `bison -d src/parser.y` :             │
  │    • Définit les numéros uniques des 46 tokens (258..303)           │
  │    • Définit le type union YYSTYPE et `extern YYSTYPE yylval;`      │
  └─────────────────────────────────────────────────────────────────────┘
           │  appels successifs de yyparse() à yylex()
           ▼
  ┌─────────────────────────────────────────────────────────────────────┐
  │ 3. ANALYSEUR SYNTAXIQUE — Bison (src/parser.y -> parser.tab.c)      │
  │    Automate à pile LALR(1) exécuté par yyparse() :                  │
  │    • Vérifie que l'ordre des jetons respecte la grammaire BNF       │
  │    • Lors de chaque RÉDUCTION, exécute l'action C `{ $$ = ... }`    │
  │      qui assemble un nœud de l'Arbre Syntaxique Abstrait (AST)      │
  │    • En cas d'erreur, appelle yyerror() avec la ligne et le lexème  │
  └─────────────────────────────────────────────────────────────────────┘
           │  pointeur racine `ASTNode *ast_racine`
           ▼
  ┌─────────────────────────────────────────────────────────────────────┐
  │ 4. ARBRE SYNTAXIQUE ABSTRAIT & PILOTE (src/ast.c + src/main.c)      │
  │    • Si erreur lexicale ou syntaxique : libère la mémoire, code 1   │
  │    • Si succès : confirme la validité, affiche l'AST si `--ast`,    │
  │      puis libère proprement tout l'arbre et le tampon Flex (code 0) │
  └─────────────────────────────────────────────────────────────────────┘
```

---

## 3. Explication détaillée fichier par fichier

Voici l'inventaire exhaustif de tous les fichiers présents sur votre branche `dev_KAMGAx86` et leur utilité exacte.

### 3.1. Dossier `docs/` (Spécification et Tâche 04)

| Fichier | Rôle précis |
| :--- | :--- |
| **`docs/grammaire.txt`** | Spécification formelle officielle du Projet 3 : quadruplet $G = (N, T, P, S)$, 54 productions BNF, priorités, avertissement sur la vérification des conflits Bison, table de correspondance Flex/Bison, limites sémantiques et check-list de validation en 14 points. |
| **`docs/analyse_syntaxique_theorique.md`** | **Livrable officiel de la Tâche 04**. Contient : (1) classification de Chomsky Type 2 ; (2) comparaison BNF vs EBNF et traduction EBNF complète ; (3) explication pédagogique de chaque production (§2.1 à §2.9) ; (4) tableau et démonstration des 8 niveaux de priorité/associativité ; (5) analyse LALR(1) des ensembles `PREMIER`/`SUIVANT` et **démonstration/résolution des 6 conflits Shift/Reduce** de `<liste_instructions>` ; (6) frontière syntaxe vs sémantique ; (7) **5 exemples complets d'analyses syntaxiques** (arbres, trace pas-à-pas Décalage/Réduction sur `t[i + 1] <- x * 2;`, AST d'un programme complet et étude de 4 erreurs syntaxiques). |
| **`docs/explication_complete_travail.md`** | Ce guide complet expliquant toute l'architecture, chaque fichier et le fonctionnement détaillé de votre code. |

---

### 3.2. Dossier `src/` (Cœur du compilateur — Tâche 05 + intégration Tâche 03)

#### A. `src/ast.h` — Définition des structures de données de l'Arbre Syntaxique Abstrait
Ce fichier d'en-tête définit la représentation en mémoire d'un programme reconnu par Bison :
- **`TypeScalaireAST`** : énumération des 4 types primitifs (`TYPE_AST_ENTIER`, `TYPE_AST_REEL`, `TYPE_AST_CHAINE`, `TYPE_AST_BOOLEEN`).
- **`OperateurAST`** : énumération des 14 opérateurs du langage (`OP_OU`, `OP_ET`, `OP_NON`, `OP_EGAL`, `OP_DIFF`, `OP_INF`, `OP_INF_EGAL`, `OP_SUP`, `OP_SUP_EGAL`, `OP_PLUS`, `OP_MOINS`, `OP_MULT`, `OP_DIV`, `OP_MOINS_UNAIRE`). Noter la distinction explicite entre `OP_MOINS` (`a - b`, binaire) et `OP_MOINS_UNAIRE` (`-a`, unaire).
- **`NatureNoeudAST`** : énumération des **18 sortes de nœuds** possibles dans l'arbre (`AST_PROGRAMME`, `AST_DECL_SCALAIRE`, `AST_DECL_TABLEAU`, `AST_IDENT`, `AST_LVALUE_VAR`, `AST_LVALUE_TAB`, `AST_AFFECTATION`, `AST_LECTURE`, `AST_ECRIRE`, `AST_BOUCLE_POUR`, `AST_BOUCLE_TANT_QUE`, `AST_BOUCLE_REPETER`, `AST_BINOP`, `AST_UNOP`, et les 4 littéraux).
- **`struct ASTNode`** : chaque nœud porte :
  - `nature` : son étiquette `NatureNoeudAST` ;
  - `ligne` : le numéro de ligne dans le fichier `.algo` (indispensable aux futures tâches sémantiques 06–08 pour afficher la ligne exacte d'une erreur de type ou de déclaration) ;
  - `suivant` : pointeur permettant de chaîner linéairement les listes de longueur variable (déclarations, liste d'identifiants `i, j, n`, liste d'instructions d'un bloc, arguments de `Ecrire(...)`) ;
  - `union u` : sous-structure spécialisée selon la nature du nœud (par exemple `u.pour` stocke `compteur`, `debut`, `fin`, `pas` qui vaut `NULL` si `Pas` est omis, et `corps`).

#### B. `src/ast.c` — Constructeurs, affichage indenté et libération mémoire de l'AST
Implémente toutes les opérations sur `ASTNode` :
- **`ast_allouer(...)`** : alloue un nœud initialisé à zéro avec `calloc(1, sizeof(ASTNode))` et vérifie l'absence d'échec mémoire.
- **`ast_ajouter_fin(liste, element)`** : ajoute un élément en queue d'une liste chaînée par `suivant`. Utilisé par toutes les règles récursives à gauche de Bison (`liste_declarations`, `liste_identifiants`, `liste_instructions`, `liste_expressions`) afin de conserver l'ordre exact d'écriture du programme source.
- **16 fonctions constructeurs `ast_creer_*`** : appelées directement dans les actions `{ $$ = ... }` de `src/parser.y`.
- **`ast_afficher(noeud, out, niveau)`** : parcourt récursivement l'arbre et l'affiche de façon indentée (activé par l'option `--ast`).
- **`ast_liberer(noeud)`** : libère récursivement tous les sous-arbres, toutes les listes chaînées (`suivant`) et toutes les chaînes dynamiques — garantissant **zéro fuite mémoire**.

#### C. `src/parser.y` — L'analyseur syntaxique Bison (pièce maîtresse de la Tâche 05)
Traduit l'intégralité de `docs/grammaire.txt` en règles Bison LALR(1) sans aucun conflit, construit `ast_racine`, nettoie automatiquement la pile en cas d'erreur grâce à `%destructor`, et signale précisément les erreurs syntaxiques via `yyerror()`. *(Expliqué en profondeur en Section 4.)*

#### D. `src/tokens.h` et `src/lexer.l` — Unification propre entre Flex et Bison
- **`src/tokens.h`** : contient `#include "parser.tab.h"`, l'en-tête généré automatiquement par Bison. Ainsi, `src/lexer.l` et `tests/test_lexer.c` utilisent **la même source unique de vérité** que `src/parser.y` pour les numéros de jetons et l'`union YYSTYPE`.
- **`src/lexer.l`** : analyseur lexical Flex reconnaissant les 46 terminaux, les commentaires `//`, l'insensibilité à la casse (y compris `"vrai"`/`"faux"` et les mots-clés accentués UTF-8), les chaînes avec guillemets échappés `\"`, les fins de ligne Linux `LF` et Windows `CRLF`, le BOM UTF-8, et comptant toute erreur lexicale dans `nb_erreurs_lexicales`.

#### E. `src/main.c` — Pilote en ligne de commande de l'exécutable `compilateur`
Analyse les options CLI (`--ast`, `-q`/`--quiet`, `-h`/`--help`, fichier `.algo` ou `stdin`), ouvre le fichier en mode binaire `"rb"`, invoque `yyparse()`, appelle `yylex_destroy()` pour libérer le tampon interne de 16 Ko de Flex (zéro bloc résiduel sous Valgrind), affiche le verdict et l'AST si demandé, libère `ast_racine` et retourne `0` (succès), `1` (erreur lexicale/syntaxique) ou `2` (erreur d'ouverture/option CLI).

---

### 3.3. Fichiers à la racine du dépôt (Build & portabilité Windows / Linux)

| Fichier | Rôle précis |
| :--- | :--- |
| **`Makefile`** | Script de construction GNU Make **compatible nativement sous Linux/macOS/WSL et sous Windows (`OS=Windows_NT`)** et sûr en compilation parallèle (`make -j`). Fournit les cibles `make` (`compilateur`), `make test_lexer`, `make check-conflicts`, `make test` et `make clean`. |
| **`.gitattributes`** | Force la normalisation `eol=lf` sur les fichiers sources, `Makefile`, scripts et `.algo`. Garantit que sur Linux/WSL, `make`, `flex`, `bison` et `/bin/sh` ne rencontrent **jamais** de caractère parasite `\r` (`CRLF`). |
| **`.gitignore`** | Empêche les fichiers générés (`parser.tab.c`, `parser.tab.h`, `lex.yy.c`, `parser.output`, `*.o`, `compilateur`, `test_lexer`, `*.exe`) de polluer les commits Git. |
| **`README.md`** | Documentation rapide d'accueil : présentation, arborescence et commandes de compilation/exécution sous Linux et sous Windows. |

---

### 3.4. Dossier `tests/` (Validation lexicale, syntaxique, AST et multi-plateforme)

- **`tests/test_lexer.c`** : pilote unitaire permettant de tester `src/lexer.l` isolément (`make test_lexer`, compilé avec `-DLEXER_STANDALONE`) sur un fichier ou sur `stdin`, tout en libérant proprement chaque chaîne allouée et le tampon Flex.
- **`tests/run_tests.py`** : banc automatisé multi-plateforme exécutant **68 vérifications** (contrat des 46 tokens, `parser.output` à 0 conflit, test lexical des 46 familles de jetons, 10 fichiers `.algo` valides, 14 fichiers `.algo` invalides avec contrôle du numéro de ligne exact, 12 assertions structurelles sur l'AST des priorités/boucles/tableaux, équivalence `LF`/`CRLF`/`BOM UTF-8`/`stdin`, options CLI et 15 tests limites/charge à 1 000 instructions).
- **`tests/test.algo` et `tests/valides/01..09`** (10 programmes valides) :
  - `01_minimal_sans_variables.algo` : programme minimal (`<bloc_variables_opt> = epsilon`, corps vide).
  - `02_declarations_scalaires_et_tableaux.algo` : les 4 types scalaires + tableaux 1D simples et groupés.
  - `03_affectations_lire_ecrire.algo` : affectations simples et indexées `t[i + 1]`, `Lire(n)`, `Lire(t[i])`, `Ecrire(...)` variadique.
  - `04_trois_boucles.algo` : `Pour` sans `Pas`, `Pour` avec `Pas 2` et `Pas -1`, `TantQue`, `Repeter ... JusquA`.
  - `05_boucles_imbriquees.algo` : triple imbrication `Pour` $\to$ `TantQue` $\to$ `Repeter` et tri par insertion.
  - `06_priorites_arithmetiques.algo` : preuves AST sur `a + b * c`, `a - b - c`, `-a * b`, `--a`, `a / b * c`.
  - `07_priorites_logiques_et_paren.algo` : preuves AST sur `(a + b) * (c - d)`, `p Ou q Et r`, `Non a = b`, `Non Non p`, parenthèses logiques.
  - `08_algorithme_complet_tableaux.algo` : programme réaliste complet sur tableau de réels.
  - `09_cas_limites_corps_vides_et_accents.algo` : boucles à corps vide, mots-clés accentués en majuscules (`DÉBUT`, `RÉEL`, `CHAÎNE`, `BOOLÉEN`, `JUSQUÀ`, `RÉPÉTER`, `ÉCRIRE`), chaîne vide `""`.
- **`tests/invalides/01..14`** (14 programmes invalides devant être rejetés) :
  - `01` `Algorithme` manquant · `02` `Variables` vide · `03` `Tableau[n]` non littéral · `04` `Lire(n + 1)` non-lvalue · `05` `Ecrire()` vide · `06` comparaison chaînée `a < b < c` · `07` `FinPour` sans `;` · `08` `Pour t[i] <- ...` · `09` `Repeter` sans `JusquA` · `10` parenthèse non fermée · `11` caractère illégal `@` · `12` chaîne non fermée · `13` erreur lexicale `$` isolée · `14` instructions après `Fin`.

---

## 4. Comprendre `src/parser.y` dans les moindres détails (Bison de A à Z)

Un fichier Bison est divisé en **3 parties** séparées par `%%` : (1) déclarations et en-tête C, (2) règles grammaticales et actions `{ ... }`, (3) fonctions C auxiliaires (`yyerror`).

### 4.1. Toutes les directives de l'en-tête expliquées

1. **`%code requires { #include "ast.h" }`** : place `#include "ast.h"` tout en haut de `parser.tab.h` avant `union YYSTYPE`, pour que `src/lexer.l` et `tests/test_lexer.c` connaissent `ASTNode`, `TypeScalaireAST` et `OperateurAST`.
2. **`%define parse.error verbose`** : produit des diagnostics explicites indiquant le jeton inattendu et les jetons attendus (ex. `syntax error, unexpected ECRIRE, expecting POINT_VIRGULE`).
3. **`%union { ... }`** : définit le type `YYSTYPE` de la pile sémantique de Bison (`entier`, `reel`, `chaine`, `booleen` remplis par Flex dans `yylval`, et `type_scal`, `operateur`, `noeud` remontés par les non-terminaux).
4. **`%destructor { free($$); } <chaine>` et `%destructor { ast_liberer($$); } <noeud>`** : si une erreur syntaxique interrompt l'analyse en plein milieu d'un fichier, Bison dépile automatiquement tous les éléments déjà construits et invoque ces destructeurs — **aucune fuite mémoire n'est possible même sur un programme invalide**. *(L'axiome `programme` écrit directement dans `ast_racine` sans `%type <noeud>`, afin que Bison ne détruise pas l'arbre final en cas de succès.)*
5. **`%token`, `%type` et `%start programme`** : déclarent les 46 terminaux, typent chaque non-terminal et fixent `<programme>` comme axiome $S$ (§5 de `grammaire.txt`).

### 4.2. Fonctionnement de `$$`, `$1`, `$2`, ... dans les actions C

Exemple sur la boucle `POUR` :
```yacc
/*          $1    $2          $3          $4         $5     $6         $7      $8    $9                 $10      $11 */
boucle_pour
    : POUR IDENTIFIANT AFFECTATION expression JUSQUA expression pas_opt FAIRE liste_instructions FIN_POUR POINT_VIRGULE
        { $$ = ast_creer_pour($2, $4, $6, $7, $9, $4 ? $4->ligne : yylineno); }
    ;
```
Chaque symbole du membre droit est repéré par sa position `$1..$11`. Lorsque les 11 éléments sont au sommet de la pile, Bison **réduit** la règle et exécute le bloc C qui place le nouveau nœud `AST_BOUCLE_POUR` dans `$$`.

### 4.3. Encodage structurel des priorités (sans `%left` ni `%right`)

La grammaire n'utilise aucune rustine `%left`/`%right` : la cascade `expression -> expr_ou -> expr_et -> expr_non -> expr_comparaison -> expr_arith -> terme -> facteur` impose structurellement l'ordre de réduction :
- Plus un opérateur est **bas** dans cette chaîne (`MOINS` unaire dans `facteur`, `*`/`/` dans `terme`), plus il est réduit **tôt** (priorité forte).
- La **récursion à gauche** (`expr_arith : expr_arith MOINS terme`) force l'associativité à gauche `(a - b) - c` et maintient la pile en $O(1)$.
- La **récursion à droite** (`expr_non : NON expr_non`, `facteur : MOINS facteur`) permet d'empiler les opérateurs préfixes `Non Non p` = `Non (Non p)`.
- L'**absence de récursion** sur `expr_comparaison` interdit naturellement `a < b < c`.

### 4.4. Résolution des 6 conflits Shift/Reduce de `<liste_instructions>`

La règle papier `<liste_instructions> ::= <instruction> | <liste_instructions> <instruction> | epsilon` permet de dériver une instruction unique $i_1$ de deux manières différentes (directement via `<instruction>`, ou via `epsilon` suivi de `<liste_instructions> <instruction>`), ce qui provoque **6 conflits Shift/Reduce** dans Bison. Sa forme canonique équivalente :
```yacc
liste_instructions
    : %empty                         { $$ = NULL; }
    | liste_instructions instruction { $$ = ast_ajouter_fin($1, $2); }
    ;
```
reconnaît **exactement le même langage** avec **0 conflit Shift/Reduce et 0 conflit Reduce/Reduce** dans `parser.output`.

---

## 5. Comprendre l'intégration entre Flex (`src/lexer.l`) et Bison (`src/parser.y`)

Sur la branche initiale `dev_Armel`, le lexer avait été écrit avant que `src/parser.y` n'existe. Pour que les deux modules fonctionnent ensemble sous GCC (Windows et Linux GCC 10+ `-fno-common`), **5 ajustements clés** ont été réalisés :

1. **Numéros de tokens unifiés (`src/tokens.h` $\to$ `#include "parser.tab.h"`)** :  
   Sur `dev_Armel`, `tokens.h` définissait manuellement `#define ALGORITHME 1 .. 46`. Or Bison réserve `0..257` et numérote ses `%token` à partir de `258`. En faisant inclure `parser.tab.h` par `src/tokens.h`, Flex et Bison parlent **exactement le même code numérique**.
2. **Suppression des doubles définitions globales (`yylval` et `yyerror`)** :  
   `parser.tab.c` définit déjà `YYSTYPE yylval;`. Dans `src/lexer.l`, `YYSTYPE yylval;` n'est donc compilé **que** si `-DLEXER_STANDALONE` est activé (cible `make test_lexer`). De même, `yyerror()` est défini une seule fois dans `src/parser.y`.
3. **Correction de `"Vrai"|"Faux"` en mode insensible à la casse** :  
   Avec `%option case-insensitive`, l'entrée `"vrai"` donne `yytext[0] == 'v'`. Le test `(yytext[0] == 'V')` renvoyait `0` (`Faux`) ! Il a été corrigé en `(yytext[0] == 'V' || yytext[0] == 'v')`.
4. **Compatibilité multi-plateforme (Linux `LF`, Windows `CRLF`, BOM UTF-8 et accents)** :  
   `src/lexer.l` ignore le BOM UTF-8 (`\xef\xbb\xbf`), gère `\r\n` et `\n`, reconnaît toutes les variantes accentuées (`Début`/`DÉBUT`, `Réel`/`RÉEL`, `Chaîne`, `Booléen`, `Jusquà`, `Répéter`, `Écrire`), supporte les guillemets échappés `\"` et compte les erreurs lexicales dans `nb_erreurs_lexicales` afin qu'un caractère illégal fasse toujours échouer la compilation avec le code `1`.
5. **Zéro warning C99 et zéro bloc mémoire résiduel** :  
   `%option nounput noinput never-interactive` supprime les fonctions inutilisées et l'appel non-C99 `fileno()`, tandis que `yylex_destroy()` libère le tampon interne de Flex à la sortie de `main()`.

---

## 6. Comment votre AST sert de socle aux tâches suivantes (06, 07 et 08)

Une fois `yyparse()` terminé avec succès dans `src/main.c`, la variable globale `ASTNode *ast_racine` contient tout le programme structuré et prêt à être parcouru récursivement :
- **Tâche 06 (Table des symboles)** : parcourt `ast_racine->u.programme.declarations` ; pour chaque `AST_DECL_SCALAIRE` ou `AST_DECL_TABLEAU`, insère chaque identifiant avec son `type_scalaire`, sa `taille_tableau` et son numéro `ligne` (détection des doublons).
- **Tâche 07 (Analyse sémantique des types)** : parcourt `ast_racine->u.programme.instructions`, vérifie que chaque `AST_LVALUE_VAR`/`AST_LVALUE_TAB` est déclaré, infère le type de chaque `AST_BINOP`/`AST_UNOP`, vérifie la compatibilité de `AST_AFFECTATION` et détecte les divisions par zéro constantes.
- **Tâche 08 (Sémantique des boucles et tableaux)** : vérifie sur `AST_DECL_TABLEAU` que `taille_tableau > 0`, sur `AST_LVALUE_TAB` que l'indice est entier (et dans `[0, taille - 1]` s'il est constant), et sur `AST_BOUCLE_POUR`/`AST_BOUCLE_TANT_QUE`/`AST_BOUCLE_REPETER` la validité des bornes, du pas et des conditions booléennes.

Aucune règle grammaticale de `src/parser.y` n'aura besoin d'être cassée lors de l'intégration finale par le chef de groupe !

---

## 7. Guide de démonstration (Linux & Windows) et Questions/Réponses de soutenance

### 7.1. Commandes essentielles à connaître par cœur

```bash
# 1. Compiler le compilateur et lancer toute la batterie de tests (Linux / WSL / MSYS2)
make
make test

# 2. Tester un programme valide et afficher son Arbre Syntaxique Abstrait (AST)
./compilateur --ast tests/valides/06_priorites_arithmetiques.algo
./compilateur --ast tests/valides/05_boucles_imbriquees.algo

# 3. Montrer la détection précise d'une erreur syntaxique
./compilateur tests/invalides/06_comparaison_chainee.algo
# -> Erreur syntaxique ligne 7 (pres de '<') : syntax error, unexpected INF, expecting POINT_VIRGULE

# 4. Prouver que Bison génère 0 conflit dans parser.output
bison -Wall -Werror -d -v src/parser.y
```

### 7.2. Questions classiques du jury en soutenance (et vos réponses)

1. **« Pourquoi n'avez-vous pas mis `%left PLUS MOINS` et `%left MULT DIV` dans `src/parser.y` ? »**  
   *Réponse* : Parce que notre grammaire encode déjà structurellement les 8 niveaux de priorité et les associativités via la hiérarchie `expr_ou -> expr_et -> expr_non -> expr_comparaison -> expr_arith -> terme -> facteur`. La grammaire étant non ambiguë par construction, Bison n'a aucun conflit à résoudre par `%left` ou `%right`.
2. **« Avez-vous eu des conflits Shift/Reduce en compilant la grammaire avec Bison ? »**  
   *Réponse* : Oui, exactement comme l'annonçait l'avertissement de la section 4 de `grammaire.txt` ! La règle papier `<liste_instructions> ::= <instruction> | <liste_instructions> <instruction> | epsilon` générait **6 conflits Shift/Reduce** car une instruction seule possédait deux dérivations. En supprimant la branche redondante `<instruction>` pour garder `%empty | liste_instructions instruction`, le langage reconnu reste identique et Bison passe à **0 conflit Shift/Reduce et 0 conflit Reduce/Reduce**.
3. **« Pourquoi `a < b < c` est-il refusé dès l'analyse syntaxique ? »**  
   *Réponse* : Parce que `<expr_comparaison> ::= <expr_arith> | <expr_arith> <operateur_comparaison> <expr_arith>` n'est ni récursive à gauche ni récursive à droite : un seul comparateur est autorisé au même niveau sans parenthèses.
4. **« Pourquoi `Tableau[0] De Entier;` est-il accepté par votre parser alors qu'un tableau de taille 0 est invalide ? »**  
   *Réponse* : Sur le plan lexical et syntaxique, `0` est bien un `ENTIER_LIT`, contrairement à `Tableau[n]` où `n` est un `IDENTIFIANT` rejeté par le parser. Vérifier la valeur numérique `taille > 0` relève de l'**analyse sémantique** (§6 de `grammaire.txt`, Tâche 08), pas de la grammaire hors-contexte.
5. **« Comment évitez-vous les fuites mémoire lorsqu'un fichier `.algo` contient une erreur syntaxique ? »**  
   *Réponse* : Grâce aux directives `%destructor { free($$); } <chaine>` et `%destructor { ast_liberer($$); } <noeud>` dans `src/parser.y`, complétées par `ast_liberer(ast_racine)` et `yylex_destroy()` dans `src/main.c`.
6. **« Comment fonctionne le lien entre Flex et Bison ? »**  
   *Réponse* : Bison génère `parser.tab.h` (inclus via `src/tokens.h`), qui partage les codes des 46 terminaux et l'`union YYSTYPE`. À chaque appel de `yylex()` par `yyparse()`, Flex renvoie le code du terminal et remplit `yylval` si le jeton porte une valeur (`IDENTIFIANT`, `ENTIER_LIT`, `REEL_LIT`, `CHAINE_LIT`, `BOOLEEN_LIT`).





