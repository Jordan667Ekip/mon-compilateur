# Analyse Syntaxique Théorique — Projet 3 : Boucles et Tableaux

**Livrable — Tâche 04 : Étude de `grammaire.txt`, règles BNF/EBNF, priorités des opérateurs, constructions du langage et exemples d'analyses syntaxiques**

---

## Table des matières

1. [Cadre formel de la grammaire $G = (N, T, P, S)$](#1-cadre-formel-de-la-grammaire-g--n-t-p-s)
2. [Formalismes BNF et EBNF : représentation et traduction](#2-formalismes-bnf-et-ebnf--représentation-et-traduction)
3. [Étude détaillée des productions et constructions du langage](#3-étude-détaillée-des-productions-et-constructions-du-langage)
4. [Hiérarchie des priorités et associativités des opérateurs](#4-hiérarchie-des-priorités-et-associativités-des-opérateurs)
5. [Analyse LALR(1), ensembles PREMIER/SUIVANT et résolution des conflits Bison](#5-analyse-lalr1-ensembles-premiersuivant-et-résolution-des-conflits-bison)
6. [Frontière entre analyse syntaxique et contrôles sémantiques](#6-frontière-entre-analyse-syntaxique-et-contrôles-sémantiques)
7. [Exemples complets d'analyses syntaxiques](#7-exemples-complets-danalyses-syntaxiques)

---

## 1. Cadre formel de la grammaire $G = (N, T, P, S)$

La grammaire étudiée dans `docs/grammaire.txt` est une **grammaire algébrique (hors-contexte, Type 2 de Chomsky)** définie par $G = (N, T, P, S)$ :
- **$S = \langle\text{programme}\rangle$** : axiome unique (symbole de départ `%start programme` dans Bison).
- **$|N| = 26$ non-terminaux** répartis en 5 couches : structure globale (`<programme>`, `<bloc_variables_opt>`), déclarations (`<liste_declarations>`, `<declaration>`, `<liste_identifiants>`, `<type_scalaire>`), instructions simples (`<liste_instructions>`, `<instruction>`, `<lvalue>`, `<affectation>`, `<lecture>`, `<ecriture>`, `<liste_expressions>`), boucles (`<boucle_pour>`, `<pas_opt>`, `<boucle_tantque>`, `<boucle_repeter>`) et expressions (`<expression>`, `<expr_ou>`, `<expr_et>`, `<expr_non>`, `<expr_comparaison>`, `<operateur_comparaison>`, `<expr_arith>`, `<terme>`, `<facteur>`).
- **$|T| = 46$ terminaux** retournés par Flex : 23 mots-clés, `AFFECTATION` (`<-`), 6 comparateurs, 4 opérateurs arithmétiques, 7 signes de ponctuation, `IDENTIFIANT` et 4 littéraux (`ENTIER_LIT`, `REEL_LIT`, `CHAINE_LIT`, `BOOLEEN_LIT`).
- **$|P| = 54$ productions BNF** (sans structure `SI / SINON / SINON_SI`, volontairement exclue du Projet 3 consacré aux boucles et tableaux).

---

## 2. Formalismes BNF et EBNF : représentation et traduction

### 2.1. Méta-symboles BNF vs EBNF

- En **BNF**, seules la concaténation, l'alternative (`|`) et la chaîne vide (`epsilon`) existent : l'optionnalité et la répétition nécessitent des non-terminaux auxiliaires et de la récursivité.
- En **EBNF** (ISO/IEC 14977), `[ X ]` exprime l'option ($0$ ou $1$), `{ X }` la répétition ($0..n$) et `( X | Y )` le groupement factorisé.

### 2.2. Réécriture EBNF synthétique du langage

```ebnf
programme        = ALGORITHME IDENTIFIANT [ VARIABLES declaration { declaration } ]
                   DEBUT { instruction } FIN ;
declaration      = IDENTIFIANT { "," IDENTIFIANT } ":"
                   ( type_scalaire | TABLEAU "[" ENTIER_LIT "]" DE type_scalaire ) ";" ;
type_scalaire    = TYPE_ENTIER | TYPE_REEL | TYPE_CHAINE | TYPE_BOOLEEN ;
instruction      = affectation | lecture | ecriture
                 | boucle_pour | boucle_tantque | boucle_repeter ;
lvalue           = IDENTIFIANT [ "[" expression "]" ] ;
affectation      = lvalue "<-" expression ";" ;
lecture          = LIRE "(" lvalue ")" ";" ;
ecriture         = ECRIRE "(" expression { "," expression } ")" ";" ;
boucle_pour      = POUR IDENTIFIANT "<-" expression JUSQUA expression
                   [ PAS expression ] FAIRE { instruction } FIN_POUR ";" ;
boucle_tantque   = TANT_QUE expression FAIRE { instruction } FIN_TANT_QUE ";" ;
boucle_repeter   = REPETER { instruction } JUSQUA expression ";" ;
expression       = expr_ou ;
expr_ou          = expr_et { OU expr_et } ;
expr_et          = expr_non { ET expr_non } ;
expr_non         = { NON } expr_comparaison ;
expr_comparaison = expr_arith [ ( "=" | "<>" | "<" | "<=" | ">" | ">=" ) expr_arith ] ;
expr_arith       = terme { ( "+" | "-" ) terme } ;
terme            = facteur { ( "*" | "/" ) facteur } ;
facteur          = ENTIER_LIT | REEL_LIT | CHAINE_LIT | BOOLEEN_LIT
                 | lvalue | "(" expression ")" | "-" facteur ;
```

### 2.3. Choix de la récursion à gauche en BNF pour Bison

Dans un analyseur ascendant **LALR(1)** généré par Bison :
- Les listes et opérateurs binaires associatifs à gauche utilisent la **récursion à gauche** (`L ::= L x | x`), ce qui déclenche la réduction immédiatement après chaque élément et maintient une profondeur de pile bornée en **$O(1)$**.
- Les opérateurs préfixes unaires (`NON <expr_non>`, `MOINS <facteur>`) utilisent la **récursion à droite**, car l'opérateur précède son opérande (`NON NON p` = `NON (NON p)`).

---

## 3. Étude détaillée des productions et constructions du langage

### 3.1. Structure générale d'un programme (§2.1)

```bnf
<programme>          ::= ALGORITHME IDENTIFIANT <bloc_variables_opt> DEBUT <liste_instructions> FIN
<bloc_variables_opt> ::= VARIABLES <liste_declarations> | epsilon
```

- **En-tête obligatoire** : tout programme débute par le mot-clé `ALGORITHME` suivi d'un `IDENTIFIANT` donnant son nom.
- **Section déclarative facultative** : `<bloc_variables_opt>` dérive soit vers `VARIABLES <liste_declarations>`, soit vers `epsilon` (programme sans variable). En revanche, dès que `VARIABLES` est écrit, `<liste_declarations>` exige **au moins une déclaration** (`VARIABLES` immédiatement suivi de `DEBUT` est syntaxiquement rejeté).
- **Corps du programme** : encadré par `DEBUT` et `FIN`, contenant zéro, une ou plusieurs instructions. Aucun point-virgule n'est requis après `FIN`.

### 3.2. Déclarations de variables scalaires et de tableaux (§2.2)

```bnf
<liste_declarations> ::= <declaration> | <liste_declarations> <declaration>
<declaration>        ::= <liste_identifiants> DEUX_POINTS <type_scalaire> POINT_VIRGULE
                       | <liste_identifiants> DEUX_POINTS TABLEAU CROCHET_OUVRANT ENTIER_LIT
                         CROCHET_FERMANT DE <type_scalaire> POINT_VIRGULE
<liste_identifiants> ::= IDENTIFIANT | <liste_identifiants> VIRGULE IDENTIFIANT
<type_scalaire>      ::= TYPE_ENTIER | TYPE_REEL | TYPE_CHAINE | TYPE_BOOLEEN
```

- **Déclaration groupée** : `<liste_identifiants>` autorise la factorisation de plusieurs variables de même nature sur une même ligne (`i, j, n : Entier;` ou `t1, t2 : Tableau[20] De Reel;`).
- **Distinction scalaire / tableau** : les deux alternatives de `<declaration>` partagent le préfixe `<liste_identifiants> DEUX_POINTS`, ce qui est parfaitement supporté par un automate ascendant LALR(1) : après `:`, un seul jeton de prévision suffit à trancher entre `TABLEAU` et un jeton de `<type_scalaire>`.
- **Taille statique littérale des tableaux** : la grammaire impose le terminal `ENTIER_LIT` entre crochets (`Tableau[10] De Entier;`). Une taille symbolique ou calculée (`Tableau[n]` ou `Tableau[5 + 5]`) est refusée dès l'analyse syntaxique, tandis qu'une taille nulle `Tableau[0]` est syntaxiquement acceptée (puisque `0` est un `ENTIER_LIT`) mais devra être rejetée lors du contrôle sémantique (§6).

### 3.3. Instructions, valeurs gauches `<lvalue>` et entrées/sorties (§2.3 à §2.5)

```bnf
<instruction>        ::= <affectation> | <lecture> | <ecriture>
                       | <boucle_pour> | <boucle_tantque> | <boucle_repeter>
<lvalue>             ::= IDENTIFIANT | IDENTIFIANT CROCHET_OUVRANT <expression> CROCHET_FERMANT
<affectation>        ::= <lvalue> AFFECTATION <expression> POINT_VIRGULE
<lecture>            ::= LIRE PAREN_OUVRANTE <lvalue> PAREN_FERMANTE POINT_VIRGULE
<ecriture>           ::= ECRIRE PAREN_OUVRANTE <liste_expressions> PAREN_FERMANTE POINT_VIRGULE
<liste_expressions>  ::= <expression> | <liste_expressions> VIRGULE <expression>
```

- **Rôle central de `<lvalue>`** (*left-value*, emplacement mémoire adressable) : unifie une variable scalaire (`x`) et une cellule de tableau indexée par une expression quelconque (`t[2 * i + 1]`).
  - Utilisée à gauche de `<-` dans `<affectation>` (`t[i] <- x + 1;`).
  - Utilisée comme cible unique de `<lecture>` (`Lire(n);` ou `Lire(t[i]);`) : cela interdit **dès la syntaxe** des écritures absurdes telles que `Lire(n + 1);` ou `Lire(42);`.
  - Réutilisée dans `<facteur>` en lecture de valeur (*r-value*), évitant tout conflit avec `IDENTIFIANT`.
- **Sortie variadique `<ecriture>`** : contrairement à `Lire` qui attend exactement une `<lvalue>`, `Ecrire` accepte une `<liste_expressions>` non vide séparée par des virgules (`Ecrire("t[", i, "] = ", t[i]);`).

### 3.4. Les trois structures de boucles (§2.6 à §2.8)

```bnf
<boucle_pour>    ::= POUR IDENTIFIANT AFFECTATION <expression> JUSQUA <expression>
                     <pas_opt> FAIRE <liste_instructions> FIN_POUR POINT_VIRGULE
<pas_opt>        ::= PAS <expression> | epsilon
<boucle_tantque> ::= TANT_QUE <expression> FAIRE <liste_instructions> FIN_TANT_QUE POINT_VIRGULE
<boucle_repeter> ::= REPETER <liste_instructions> JUSQUA <expression> POINT_VIRGULE
```

| Critère | `POUR ... FIN_POUR ;` | `TANT_QUE ... FIN_TANT_QUE ;` | `REPETER ... JUSQUA ... ;` |
| :--- | :--- | :--- | :--- |
| **Compteur** | `IDENTIFIANT` simple imposé (pas `t[i]`) | Libre (géré dans le corps) | Libre (géré dans le corps) |
| **Évaluation du test** | Bornes initiale/finale + `PAS` optionnel | **Pré-testée** ($0$ à $n$ passages) | **Post-testée** ($1$ à $n$ passages) |
| **Sens de la condition** | Progression jusqu'à la borne `JUSQUA` | Condition de **maintien** | Condition d'**arrêt** (`JUSQUA`) |
| **Fermeture explicite** | `FIN_POUR POINT_VIRGULE` | `FIN_TANT_QUE POINT_VIRGULE` | `JUSQUA <expression> POINT_VIRGULE` |

Remarques syntaxiques essentielles :
1. **Point-virgule obligatoire en fin de boucle** : les trois boucles se terminent toutes par `POINT_VIRGULE` (`FinPour;`, `FinTantQue;`, `JusquA <expr>;`). L'oubli du `;` après `FinPour` ou `FinTantQue` constitue une erreur syntaxique.
2. **Imbrication sans ambiguïté** : chaque boucle contenant `<liste_instructions>` et possédant son propre délimiteur fermant explicite, toute combinaison de boucles imbriquées (`Pour` dans `Pour`, `TantQue` dans `Pour`, `Repeter` dans `TantQue`, etc.) est analysée de façon unique, sans aucun phénomène analogue au *dangling-else*.

### 3.5. Sous-grammaire stratifiée des expressions (§2.9)

```bnf
<expression>            ::= <expr_ou>
<expr_ou>               ::= <expr_ou> OU <expr_et> | <expr_et>
<expr_et>               ::= <expr_et> ET <expr_non> | <expr_non>
<expr_non>              ::= NON <expr_non> | <expr_comparaison>
<expr_comparaison>      ::= <expr_arith> | <expr_arith> <operateur_comparaison> <expr_arith>
<operateur_comparaison> ::= EGAL | DIFF | INF | INF_EGAL | SUP | SUP_EGAL
<expr_arith>            ::= <expr_arith> PLUS <terme> | <expr_arith> MOINS <terme> | <terme>
<terme>                 ::= <terme> MULT <facteur> | <terme> DIV <facteur> | <facteur>
<facteur>               ::= ENTIER_LIT | REEL_LIT | CHAINE_LIT | BOOLEEN_LIT
                          | <lvalue> | PAREN_OUVRANTE <expression> PAREN_FERMANTE
                          | MOINS <facteur>
```

Au lieu d'écrire une règle plate ambiguë `<expr> ::= <expr> OP <expr>` corrigée a posteriori par `%left` / `%right`, la grammaire **encode structurellement** les priorités par une cascade de 7 paliers de non-terminaux : plus un non-terminal est **profond** (proche de `<facteur>`), plus il est réduit **tôt** dans l'arbre syntaxique et donc plus sa priorité est **forte**.

---

## 4. Hiérarchie des priorités et associativités des opérateurs

| Niveau | Non-terminal | Opérateurs / Constructions | Associativité | Mécanisme grammatical dans $P$ |
| :---: | :--- | :--- | :---: | :--- |
| **1 (min)** | `<expr_ou>` | `OU` | Gauche | Récursion à gauche `<expr_ou> OU <expr_et>` |
| **2** | `<expr_et>` | `ET` | Gauche | Récursion à gauche `<expr_et> ET <expr_non>` |
| **3** | `<expr_non>` | `NON` (unaire préfixe) | Droite | Récursion à droite `NON <expr_non>` |
| **4** | `<expr_comparaison>` | `=`, `<>`, `<`, `<=`, `>`, `>=` | **Non associatif** | Non récursif : `<expr_arith> op <expr_arith>` |
| **5** | `<expr_arith>` | `+`, `-` (binaire) | Gauche | Récursion à gauche `<expr_arith> (+|-) <terme>` |
| **6** | `<terme>` | `*`, `/` | Gauche | Récursion à gauche `<terme> (*|/) <facteur>` |
| **7** | `<facteur>` | `-` (unaire négation) | Droite | Récursion à droite `MOINS <facteur>` |
| **8 (max)** | `<facteur>` / `<lvalue>` | `( <expression> )`, `id[expr]`, littéraux | — | Délimiteurs fermés `(...)` et `[...]` |

### Conséquences notables sur l'interprétation des expressions

1. **Priorité de `-` unaire sur `*` et `/`** : `<facteur> ::= MOINS <facteur>` étant situé sous `<terme>`, `-a * b` est analysé comme `(-a) * b`, et `--a` comme `-(-a)`.
2. **Portée de `NON` sur une comparaison** : `<expr_non>` dominant `<expr_comparaison>`, l'expression `NON a = b` est analysée sans parenthèses comme `NON (a = b)` (la comparaison `a = b` est réduite d'abord en `<expr_comparaison>`, puis enveloppée par `NON`).
3. **Priorité de `ET` sur `OU`** : `p OU q ET r` est analysé comme `p OU (q ET r)`.
4. **Interdiction des comparaisons chaînées** : `<expr_comparaison>` ne pouvant pas s'appeler lui-même, `a < b < c` échoue dès le second `<` (erreur syntaxique), sauf parenthésage explicite `(a < b) = Vrai`.
5. **Forçage de priorité par parenthèses** : `<facteur> ::= PAREN_OUVRANTE <expression> PAREN_FERMANTE` réinjecte le sommet `<expression>` au niveau atomique `<facteur>`, ce qui fait de `(a + b) * c` un produit dont le facteur gauche est la somme `a + b`.

---

## 5. Analyse LALR(1), ensembles PREMIER/SUIVANT et résolution des conflits Bison

### 5.1. Vérification des points de branchement clés (1 jeton de prévision)

- **Bloc optionnel `VARIABLES`** : $\text{PREMIER}(\langle\text{bloc\_variables\_opt}\rangle) = \{\text{VARIABLES}, \varepsilon\}$ et $\text{SUIVANT}(\langle\text{bloc\_variables\_opt}\rangle) = \{\text{DEBUT}\}$. Comme $\{\text{VARIABLES}\} \cap \{\text{DEBUT}\} = \emptyset$, la décision Décaler / Réduire $\varepsilon$ est déterministe.
- **Pas optionnel `PAS`** : $\text{PREMIER}(\langle\text{pas\_opt}\rangle) = \{\text{PAS}, \varepsilon\}$ et $\text{SUIVANT}(\langle\text{pas\_opt}\rangle) = \{\text{FAIRE}\}$ : ensembles disjoints.
- **Variable simple vs tableau `<lvalue>`** : après `IDENTIFIANT`, le jeton `CROCHET_OUVRANT` (`[`) n'appartient jamais à $\text{SUIVANT}(\langle\text{lvalue}\rangle) = \{\text{AFFECTATION}, \text{PAREN\_FERMANTE}, \text{MULT}, \text{DIV}, \text{PLUS}, \text{MOINS}, \text{EGAL}, \dots\}$. Dès lors, `[` déclenche un décalage unique vers l'accès indexé, et tout autre jeton réduit `lvalue -> IDENTIFIANT`.

### 5.2. Détection et résolution des 6 conflits Shift/Reduce de `<liste_instructions>`

Conformément à l'avertissement de la section 4 de `grammaire.txt` (*« Il faut compiler le fichier `parser.y` avec Bison et examiner les avertissements de conflits »*), l'étude de la production papier §2.3 met en évidence une **ambiguïté réelle** :

```bnf
/* Règle brute §2.3 — AMBIGUË */
<liste_instructions> ::= <instruction>
                       | <liste_instructions> <instruction>
                       | epsilon
```

**Démonstration de l'ambiguïté** : pour une séquence réduite à une seule instruction $i_1$ (par exemple `Debut x <- 1; Fin`), il existe **deux arbres de dérivation distincts** :
1. $\langle\text{liste\_instructions}\rangle \Rightarrow \langle\text{instruction}\rangle \Rightarrow i_1$
2. $\langle\text{liste\_instructions}\rangle \Rightarrow \langle\text{liste\_instructions}\rangle\ \langle\text{instruction}\rangle \Rightarrow \varepsilon\ \langle\text{instruction}\rangle \Rightarrow i_1$

Dans l'état LR suivant immédiatement `DEBUT`, `FAIRE` ou `REPETER`, l'automate contient simultanément `[liste_instructions -> . instruction]` (qui demande de **décaler** tout jeton de $\text{PREMIER}(\langle\text{instruction}\rangle)$) et `[liste_instructions -> .]` (qui demande de **réduire** $\varepsilon$, car $\text{PREMIER}(\langle\text{instruction}\rangle) \subset \text{SUIVANT}(\langle\text{liste\_instructions}\rangle)$). Bison signale alors **6 conflits Shift/Reduce** sur `{ IDENTIFIANT, LIRE, ECRIRE, POUR, TANT_QUE, REPETER }`.

**Normalisation canonique LALR(1) sans conflit** : le cas de base `<instruction>` est redondant avec `epsilon` suivi de `<liste_instructions> <instruction>`. Sa suppression donne la forme canonique standard de Kleene $L(\text{instruction})^*$ :

```bnf
/* Règle normalisée dans src/parser.y — 0 conflit S/R, 0 conflit R/R */
<liste_instructions> ::= epsilon
                       | <liste_instructions> <instruction>
```

Cette réécriture engendre **exactement le même langage** (zéro, une ou plusieurs instructions) et garantit un automate Bison **strictement LALR(1) avec 0 conflit Shift/Reduce et 0 conflit Reduce/Reduce**.

---

## 6. Frontière entre analyse syntaxique et contrôles sémantiques

Une grammaire hors-contexte valide uniquement la **structure hiérarchique** des programmes ; les propriétés dépendant du contexte (table des symboles et typage, tâches 06 à 08) relèvent de l'analyse sémantique :

| Propriété du programme | Prise en charge syntaxique (`parser.y`) | Prise en charge sémantique (Tâches 06–08) |
| :--- | :--- | :--- |
| Taille de tableau `Tableau[n]` vs `Tableau[0]` | `Tableau[n]` **rejeté** (`ENTIER_LIT` exigé) | `Tableau[0]` rejeté ($taille > 0$) |
| Cible de `Lire(...)` : `Lire(x + 1)` | **Rejeté** (`<lvalue>` exigée) | Vérifie que `x` est déclaré |
| Comparaison chaînée `a < b < c` | **Rejetée** (`<expr_comparaison>` non récursif) | Compatibilité des types comparés |
| Variable non déclarée ou redéclarée | Acceptée si bien formée | **Rejetée** via la table des symboles |
| Compatibilité des types (`x <- "abc"`, indice `t[2.5]`) | Acceptée si bien formée | **Rejetée** par le vérificateur de types |
| Conditions de boucles et pas de `POUR` | Toute `<expression>` acceptée | Booléen requis (`TantQue`/`Repeter`), pas non nul |

---

## 7. Exemples complets d'analyses syntaxiques

### 7.1. Exemple 1 — Priorités arithmétiques et effet des parenthèses

#### Cas A : `a + b * -c` (interprété comme `a + (b * (-c))`)

Dérivation droite (ordre inverse des réductions Bison) :
$$\begin{aligned}
\langle\text{expr\_arith}\rangle &\Rightarrow_{\text{d}} \langle\text{expr\_arith}\rangle\ \text{PLUS}\ \langle\text{terme}\rangle \\
&\Rightarrow_{\text{d}} \langle\text{expr\_arith}\rangle\ \text{PLUS}\ \langle\text{terme}\rangle\ \text{MULT}\ \langle\text{facteur}\rangle \\
&\Rightarrow_{\text{d}} \langle\text{expr\_arith}\rangle\ \text{PLUS}\ \langle\text{terme}\rangle\ \text{MULT}\ \text{MOINS}\ \langle\text{facteur}\rangle \\
&\Rightarrow_{\text{d}}^* \text{IDENTIFIANT}(a)\ \text{PLUS}\ \text{IDENTIFIANT}(b)\ \text{MULT}\ \text{MOINS}\ \text{IDENTIFIANT}(c)
\end{aligned}$$

Arbres syntaxiques comparés (`a + b * -c` à gauche vs `(a + b) * c` à droite) :

```text
          <expr_arith>                              <terme>
         /     |      \                            /   |   \
  <expr_arith> +    <terme>                  <terme>   *  <facteur>
       |           /   |   \                    |             |
    <terme>   <terme>  *  <facteur>         <facteur>     <lvalue>(c)
       |         |         /     \          /   |   \
   <facteur> <facteur>  MOINS <facteur>    ( <expr>  )
       |         |               |              |
  <lvalue>(a) <lvalue>(b)   <lvalue>(c)    <expr_arith>
                                           /    |     \
                                         (a)    +     (b)
```

### 7.2. Exemple 2 — Expression logique et relationnelle combinée

Soit l'expression : `Non a = b Ou c < d + 1 Et Vrai`

En vertu de la hiérarchie `+` (niv. 5) $>$ `=, <` (niv. 4) $>$ `Non` (niv. 3) $>$ `Et` (niv. 2) $>$ `Ou` (niv. 1), l'unique parenthésage induit par l'arbre de dérivation est :

$$(\text{Non }(a = b))\ \text{Ou}\ ((c < (d + 1))\ \text{Et}\ \text{Vrai})$$

```text
                            <expr_ou>
                         /      |      \
                  <expr_ou>    OU     <expr_et>
                      |               /   |    \
                  <expr_et>     <expr_et> ET  <expr_non>
                      |             |             |
                  <expr_non>   <expr_non>    BOOLEEN_LIT(Vrai)
                   /      \         |
                 NON  <expr_comp> <expr_comp>
                       /   |   \   /   |    \
                      a    =    b c    <   <expr_arith>
                                            /   |   \
                                           d    +    1
```

### 7.3. Exemple 3 — Trace pas-à-pas Décalage / Réduction (LALR(1))

Analysons l'instruction d'affectation dans un tableau : **`t[i + 1] <- x * 2;`**

Flot de jetons issu de Flex :
`ID(t) [ ID(i) + ENT(1) ] <- ID(x) * ENT(2) ; $`

| Étape | Pile syntaxique (sommet à droite) | Entrée restante | Action LALR(1) |
| :---: | :--- | :--- | :--- |
| 1 | $\emptyset$ | `ID(t) [ ID(i) + 1 ] <- ID(x) * 2 ; $` | **Décaler** `IDENTIFIANT(t)` |
| 2 | `ID(t)` | `[ ID(i) + 1 ] <- ID(x) * 2 ; $` | Prévision `[` $\Rightarrow$ **Décaler** `[` |
| 3 | `ID(t) [` | `ID(i) + 1 ] <- ID(x) * 2 ; $` | **Décaler** `IDENTIFIANT(i)` |
| 4 | `ID(t) [ ID(i)` | `+ 1 ] <- ID(x) * 2 ; $` | Prévision `+` $\neq$ `[` $\Rightarrow$ **Réduire** `lvalue -> ID` |
| 5 | `ID(t) [ <expr_arith>` | `+ 1 ] <- ID(x) * 2 ; $` | Réductions unitaires `facteur -> terme -> expr_arith` |
| 6 | `ID(t) [ <expr_arith> + 1` | `] <- ID(x) * 2 ; $` | **Décaler** `+`, **Décaler** `ENTIER_LIT(1)` |
| 7 | `ID(t) [ <expr_arith> + <terme>` | `] <- ID(x) * 2 ; $` | **Réduire** `facteur -> ENTIER_LIT`, `terme -> facteur` |
| 8 | `ID(t) [ <expr_arith>` | `] <- ID(x) * 2 ; $` | **Réduire** `expr_arith -> expr_arith PLUS terme` |
| 9 | `ID(t) [ <expression>` | `] <- ID(x) * 2 ; $` | Remontée unitaire jusqu'à `<expression>` |
| 10 | `ID(t) [ <expression> ]` | `<- ID(x) * 2 ; $` | **Décaler** `CROCHET_FERMANT` |
| 11 | `<lvalue>` | `<- ID(x) * 2 ; $` | **Réduire** `lvalue -> ID [ expression ]` |
| 12 | `<lvalue> <- ID(x)` | `* 2 ; $` | **Décaler** `<-`, **Décaler** `IDENTIFIANT(x)` |
| 13 | `<lvalue> <- <terme>` | `* 2 ; $` | Prévision `*` : **ne réduit pas** en `<expr_arith>`, garde `<terme>` |
| 14 | `<lvalue> <- <terme> * <facteur>` | `; $` | **Décaler** `*`, **Décaler** `2`, réduire en `<facteur>` |
| 15 | `<lvalue> <- <terme>` | `; $` | **Réduire** `terme -> terme MULT facteur` |
| 16 | `<lvalue> <- <expression> ;` | `$` | Remontée vers `<expression>`, puis **Décaler** `;` |
| 17 | `<instruction>` | `$` | **Réduire** `affectation -> lvalue <- expression ;` puis `instruction` |

### 7.4. Exemple 4 — Analyse d'un programme complet (tableau et boucles imbriquées)

Programme source valide :

```text
Algorithme TriEtCumul
Variables
    i, j, n, tmp : Entier;
    t : Tableau[10] De Entier;
Debut
    Lire(n);
    Pour i <- 0 JusquA n - 1 Pas 1 Faire
        Lire(t[i]);
    FinPour;
    i <- 1;
    TantQue i < n Faire
        tmp <- t[i];
        j <- i;
        Repeter
            t[j] <- t[j - 1];
            j <- j - 1;
        JusquA j <= 0;
        i <- i + 1;
    FinTantQue;
    Ecrire("Premier = ", t[0]);
Fin
```

Arbre Syntaxique Abstrait (AST) produit par les actions sémantiques de `src/parser.y` :

```text
PROGRAMME (nom="TriEtCumul")
├── DECLARATIONS
│   ├── DECL_SCALAIRE (type=Entier) : [i, j, n, tmp]
│   └── DECL_TABLEAU  (type=Entier, taille=10) : [t]
└── CORPS (6 instructions)
    ├── LIRE
    │   └── LVALUE_VAR (n)
    ├── BOUCLE_POUR (compteur=i)
    │   ├── debut : ENTIER_LIT(0)
    │   ├── fin   : BINOP(-, LVALUE_VAR(n), ENTIER_LIT(1))
    │   ├── pas   : ENTIER_LIT(1)
    │   └── corps : [ LIRE(LVALUE_TAB(t, index=LVALUE_VAR(i))) ]
    ├── AFFECTATION : LVALUE_VAR(i) <- ENTIER_LIT(1)
    ├── BOUCLE_TANT_QUE
    │   ├── cond  : BINOP(<, LVALUE_VAR(i), LVALUE_VAR(n))
    │   └── corps :
    │       ├── AFFECTATION : LVALUE_VAR(tmp) <- LVALUE_TAB(t, LVALUE_VAR(i))
    │       ├── AFFECTATION : LVALUE_VAR(j)   <- LVALUE_VAR(i)
    │       ├── BOUCLE_REPETER
    │       │   ├── corps :
    │       │   │   ├── AFFECTATION : LVALUE_TAB(t, j) <- LVALUE_TAB(t, BINOP(-, j, 1))
    │       │   │   └── AFFECTATION : LVALUE_VAR(j) <- BINOP(-, j, 1)
    │       │   └── jusqua : BINOP(<=, LVALUE_VAR(j), ENTIER_LIT(0))
    │       └── AFFECTATION : LVALUE_VAR(i) <- BINOP(+, i, 1)
    └── ECRIRE : [ CHAINE_LIT("Premier = "), LVALUE_TAB(t, ENTIER_LIT(0)) ]
```

### 7.5. Exemple 5 — Diagnostic d'erreurs syntaxiques détectées par l'automate LALR(1)

| Entrée erronée | Jeton fautif (*lookahead*) | Raison formelle du rejet dans `parser.y` |
| :--- | :---: | :--- |
| `x <- a < b < c;` | Second `<` (`INF`) | Après réduction de `a < b` en `<expr_comparaison>`, `INF` $\notin \text{SUIVANT}(\langle\text{expr\_comparaison}\rangle)$. |
| `Pour i <- 0 JusquA 5 Faire x <- i; FinPour Ecrire(x);` | `ECRIRE` | La production `<boucle_pour>` attend obligatoirement `POINT_VIRGULE` immédiatement après `FIN_POUR`. |
| `Lire(n + 1);` | `+` (`PLUS`) | Dans `LIRE ( <lvalue> )`, après `IDENTIFIANT(n)`, seuls `[` ou `)` sont légaux ; `PLUS` déclenche `syntax error`. |
| `t : Tableau[n] De Entier;` | `IDENTIFIANT(n)` | Après `TABLEAU [`, l'unique jeton autorisé par `<declaration>` est `ENTIER_LIT`. |




