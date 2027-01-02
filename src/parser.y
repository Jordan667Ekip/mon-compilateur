/*
 * src/parser.y — Analyseur syntaxique Bison (Projet 3 : Boucles et Tableaux)
 * Traduction integrale de la grammaire formelle G = (N, T, P, S) de docs/grammaire.txt
 */

%code requires {
    #include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

extern int yylex(void);
extern int yylineno;
extern char *yytext;

ASTNode *ast_racine = NULL;
int nb_erreurs_syntaxiques = 0;

void yyerror(const char *msg);
%}

%define parse.error verbose

%union {
    int entier;
    double reel;
    char *chaine;
    int booleen;
    TypeScalaireAST type_scal;
    OperateurAST operateur;
    ASTNode *noeud;
}

/* Liberation automatique des symboles empiles en cas d'erreur syntaxique */
%destructor { free($$); } <chaine>
%destructor { ast_liberer($$); } <noeud>

/* === Declaration des 46 terminaux T (identiques a src/lexer.l) === */
%token ALGORITHME VARIABLES DEBUT FIN TABLEAU DE
%token TYPE_ENTIER TYPE_REEL TYPE_CHAINE TYPE_BOOLEEN
%token POUR JUSQUA FAIRE FIN_POUR PAS
%token TANT_QUE FIN_TANT_QUE REPETER
%token LIRE ECRIRE ET OU NON
%token AFFECTATION
%token INF_EGAL SUP_EGAL DIFF INF SUP EGAL
%token PLUS MOINS MULT DIV
%token CROCHET_OUVRANT CROCHET_FERMANT
%token PAREN_OUVRANTE PAREN_FERMANTE
%token POINT_VIRGULE DEUX_POINTS VIRGULE

%token <chaine>  IDENTIFIANT CHAINE_LIT
%token <entier>  ENTIER_LIT
%token <reel>    REEL_LIT
%token <booleen> BOOLEEN_LIT

/* === Typage des non-terminaux N === */
%type <noeud>     bloc_variables_opt liste_declarations declaration liste_identifiants
%type <type_scal> type_scalaire
%type <noeud>     liste_instructions instruction lvalue
%type <noeud>     affectation lecture ecriture liste_expressions
%type <noeud>     boucle_pour pas_opt boucle_tantque boucle_repeter
%type <noeud>     expression expr_ou expr_et expr_non expr_comparaison
%type <noeud>     expr_arith terme facteur
%type <operateur> operateur_comparaison

/* Axiome S = <programme> (§1 et §5) */
%start programme

%%

/* 2.1. Structure generale du programme */
programme
    : ALGORITHME IDENTIFIANT bloc_variables_opt DEBUT liste_instructions FIN
        {
            ast_racine = ast_creer_programme($2, $3, $5, yylineno);
        }
    ;

bloc_variables_opt
    : VARIABLES liste_declarations
        { $$ = $2; }
    | %empty
        { $$ = NULL; }
    ;

/* 2.2. Declarations des variables et des tableaux */
liste_declarations
    : declaration
        { $$ = $1; }
    | liste_declarations declaration
        { $$ = ast_ajouter_fin($1, $2); }
    ;

declaration
    : liste_identifiants DEUX_POINTS type_scalaire POINT_VIRGULE
        { $$ = ast_creer_decl_scalaire($1, $3, $1 ? $1->ligne : yylineno); }
    | liste_identifiants DEUX_POINTS TABLEAU CROCHET_OUVRANT ENTIER_LIT CROCHET_FERMANT DE type_scalaire POINT_VIRGULE
        { $$ = ast_creer_decl_tableau($1, $5, $8, $1 ? $1->ligne : yylineno); }
    ;

liste_identifiants
    : IDENTIFIANT
        { $$ = ast_creer_ident($1, yylineno); }
    | liste_identifiants VIRGULE IDENTIFIANT
        { $$ = ast_ajouter_fin($1, ast_creer_ident($3, yylineno)); }
    ;

type_scalaire
    : TYPE_ENTIER   { $$ = TYPE_AST_ENTIER; }
    | TYPE_REEL     { $$ = TYPE_AST_REEL; }
    | TYPE_CHAINE   { $$ = TYPE_AST_CHAINE; }
    | TYPE_BOOLEEN  { $$ = TYPE_AST_BOOLEEN; }
    ;

/* 2.3. Liste et types d'instructions (forme canonique LALR(1) sans conflit) */
liste_instructions
    : %empty
        { $$ = NULL; }
    | liste_instructions instruction
        { $$ = ast_ajouter_fin($1, $2); }
    ;

instruction
    : affectation     { $$ = $1; }
    | lecture         { $$ = $1; }
    | ecriture        { $$ = $1; }
    | boucle_pour     { $$ = $1; }
    | boucle_tantque  { $$ = $1; }
    | boucle_repeter  { $$ = $1; }
    ;

/* 2.4. Variables simples et elements de tableaux */
lvalue
    : IDENTIFIANT
        { $$ = ast_creer_lvalue_var($1, yylineno); }
    | IDENTIFIANT CROCHET_OUVRANT expression CROCHET_FERMANT
        { $$ = ast_creer_lvalue_tab($1, $3, yylineno); }
    ;

/* 2.5. Affectation, lecture et ecriture */
affectation
    : lvalue AFFECTATION expression POINT_VIRGULE
        { $$ = ast_creer_affectation($1, $3, $1 ? $1->ligne : yylineno); }
    ;

lecture
    : LIRE PAREN_OUVRANTE lvalue PAREN_FERMANTE POINT_VIRGULE
        { $$ = ast_creer_lecture($3, $3 ? $3->ligne : yylineno); }
    ;

ecriture
    : ECRIRE PAREN_OUVRANTE liste_expressions PAREN_FERMANTE POINT_VIRGULE
        { $$ = ast_creer_ecrire($3, $3 ? $3->ligne : yylineno); }
    ;

liste_expressions
    : expression
        { $$ = $1; }
    | liste_expressions VIRGULE expression
        { $$ = ast_ajouter_fin($1, $3); }
    ;

/* 2.6. Boucle POUR */
boucle_pour
    : POUR IDENTIFIANT AFFECTATION expression JUSQUA expression pas_opt FAIRE liste_instructions FIN_POUR POINT_VIRGULE
        { $$ = ast_creer_pour($2, $4, $6, $7, $9, $4 ? $4->ligne : yylineno); }
    ;

pas_opt
    : PAS expression
        { $$ = $2; }
    | %empty
        { $$ = NULL; }
    ;

/* 2.7. Boucle TANT_QUE */
boucle_tantque
    : TANT_QUE expression FAIRE liste_instructions FIN_TANT_QUE POINT_VIRGULE
        { $$ = ast_creer_tantque($2, $4, $2 ? $2->ligne : yylineno); }
    ;

/* 2.8. Boucle REPETER */
boucle_repeter
    : REPETER liste_instructions JUSQUA expression POINT_VIRGULE
        { $$ = ast_creer_repeter($2, $4, yylineno); }
    ;

/* 2.9. Expressions (priorites encodees par la hierarchie des non-terminaux) */
expression
    : expr_ou
        { $$ = $1; }
    ;

expr_ou
    : expr_ou OU expr_et
        { $$ = ast_creer_binop(OP_OU, $1, $3, yylineno); }
    | expr_et
        { $$ = $1; }
    ;

expr_et
    : expr_et ET expr_non
        { $$ = ast_creer_binop(OP_ET, $1, $3, yylineno); }
    | expr_non
        { $$ = $1; }
    ;

expr_non
    : NON expr_non
        { $$ = ast_creer_unop(OP_NON, $2, yylineno); }
    | expr_comparaison
        { $$ = $1; }
    ;

expr_comparaison
    : expr_arith
        { $$ = $1; }
    | expr_arith operateur_comparaison expr_arith
        { $$ = ast_creer_binop($2, $1, $3, yylineno); }
    ;

operateur_comparaison
    : EGAL      { $$ = OP_EGAL; }
    | DIFF      { $$ = OP_DIFF; }
    | INF       { $$ = OP_INF; }
    | INF_EGAL  { $$ = OP_INF_EGAL; }
    | SUP       { $$ = OP_SUP; }
    | SUP_EGAL  { $$ = OP_SUP_EGAL; }
    ;

expr_arith
    : expr_arith PLUS terme
        { $$ = ast_creer_binop(OP_PLUS, $1, $3, yylineno); }
    | expr_arith MOINS terme
        { $$ = ast_creer_binop(OP_MOINS, $1, $3, yylineno); }
    | terme
        { $$ = $1; }
    ;

terme
    : terme MULT facteur
        { $$ = ast_creer_binop(OP_MULT, $1, $3, yylineno); }
    | terme DIV facteur
        { $$ = ast_creer_binop(OP_DIV, $1, $3, yylineno); }
    | facteur
        { $$ = $1; }
    ;

facteur
    : ENTIER_LIT
        { $$ = ast_creer_entier($1, yylineno); }
    | REEL_LIT
        { $$ = ast_creer_reel($1, yylineno); }
    | CHAINE_LIT
        { $$ = ast_creer_chaine($1, yylineno); }
    | BOOLEEN_LIT
        { $$ = ast_creer_booleen($1, yylineno); }
    | lvalue
        { $$ = $1; }
    | PAREN_OUVRANTE expression PAREN_FERMANTE
        { $$ = $2; }
    | MOINS facteur
        { $$ = ast_creer_unop(OP_MOINS_UNAIRE, $2, yylineno); }
    ;

%%

void yyerror(const char *msg) {
    nb_erreurs_syntaxiques++;
    if (yytext && yytext[0] != '\0') {
        fprintf(stderr, "Erreur syntaxique ligne %d (pres de '%s') : %s\n",
                yylineno, yytext, msg);
    } else {
        fprintf(stderr, "Erreur syntaxique ligne %d (fin de fichier) : %s\n",
                yylineno, msg);
    }
}

