#ifndef AST_H
#define AST_H

#include <stdio.h>

/* Types scalaires reconnus par la grammaire (§2.2) */
typedef enum {
    TYPE_AST_ENTIER = 0,
    TYPE_AST_REEL,
    TYPE_AST_CHAINE,
    TYPE_AST_BOOLEEN
} TypeScalaireAST;

/* Operateurs binaires et unaires de la hierarchie d'expressions (§2.9) */
typedef enum {
    OP_OU = 0,
    OP_ET,
    OP_NON,
    OP_EGAL,
    OP_DIFF,
    OP_INF,
    OP_INF_EGAL,
    OP_SUP,
    OP_SUP_EGAL,
    OP_PLUS,
    OP_MOINS,
    OP_MULT,
    OP_DIV,
    OP_MOINS_UNAIRE
} OperateurAST;

/* Categories de noeuds de l'Arbre Syntaxique Abstrait */
typedef enum {
    AST_PROGRAMME = 0,
    AST_DECL_SCALAIRE,
    AST_DECL_TABLEAU,
    AST_IDENT,
    AST_LVALUE_VAR,
    AST_LVALUE_TAB,
    AST_AFFECTATION,
    AST_LECTURE,
    AST_ECRIRE,
    AST_BOUCLE_POUR,
    AST_BOUCLE_TANT_QUE,
    AST_BOUCLE_REPETER,
    AST_BINOP,
    AST_UNOP,
    AST_ENTIER_LIT,
    AST_REEL_LIT,
    AST_CHAINE_LIT,
    AST_BOOLEEN_LIT
} NatureNoeudAST;

typedef struct ASTNode ASTNode;

struct ASTNode {
    NatureNoeudAST nature;
    int ligne;
    ASTNode *suivant; /* chainage des listes (declarations, idents, instructions, exprs) */

    union {
        struct {
            char *nom;
            ASTNode *declarations;
            ASTNode *instructions;
        } programme;

        struct {
            ASTNode *identifiants;
            TypeScalaireAST type_scalaire;
            int taille_tableau; /* utilise uniquement pour AST_DECL_TABLEAU */
        } declaration;

        struct {
            char *nom;
        } ident;

        struct {
            char *nom;
            ASTNode *indice; /* NULL pour variable simple, non-NULL pour tableau */
        } lvalue;

        struct {
            ASTNode *cible;
            ASTNode *valeur;
        } affectation;

        struct {
            ASTNode *cible;
        } lecture;

        struct {
            ASTNode *expressions;
        } ecrire;

        struct {
            char *compteur;
            ASTNode *debut;
            ASTNode *fin;
            ASTNode *pas; /* NULL si <pas_opt> = epsilon */
            ASTNode *corps;
        } pour;

        struct {
            ASTNode *condition;
            ASTNode *corps;
        } tantque;

        struct {
            ASTNode *corps;
            ASTNode *condition_arret;
        } repeter;

        struct {
            OperateurAST op;
            ASTNode *gauche;
            ASTNode *droite;
        } binop;

        struct {
            OperateurAST op;
            ASTNode *operande;
        } unop;

        int entier;
        double reel;
        char *chaine;
        int booleen;
    } u;
};

/* Utilitaires et constructeurs de noeuds AST */
char *ast_dupliquer_chaine(const char *src);
ASTNode *ast_ajouter_fin(ASTNode *liste, ASTNode *element);

ASTNode *ast_creer_programme(char *nom, ASTNode *decls, ASTNode *instrs, int ligne);
ASTNode *ast_creer_decl_scalaire(ASTNode *idents, TypeScalaireAST type, int ligne);
ASTNode *ast_creer_decl_tableau(ASTNode *idents, int taille, TypeScalaireAST type, int ligne);
ASTNode *ast_creer_ident(char *nom, int ligne);

ASTNode *ast_creer_lvalue_var(char *nom, int ligne);
ASTNode *ast_creer_lvalue_tab(char *nom, ASTNode *indice, int ligne);

ASTNode *ast_creer_affectation(ASTNode *cible, ASTNode *valeur, int ligne);
ASTNode *ast_creer_lecture(ASTNode *cible, int ligne);
ASTNode *ast_creer_ecrire(ASTNode *expressions, int ligne);

ASTNode *ast_creer_pour(char *compteur, ASTNode *debut, ASTNode *fin,
                        ASTNode *pas, ASTNode *corps, int ligne);
ASTNode *ast_creer_tantque(ASTNode *condition, ASTNode *corps, int ligne);
ASTNode *ast_creer_repeter(ASTNode *corps, ASTNode *condition_arret, int ligne);

ASTNode *ast_creer_binop(OperateurAST op, ASTNode *gauche, ASTNode *droite, int ligne);
ASTNode *ast_creer_unop(OperateurAST op, ASTNode *operande, int ligne);

ASTNode *ast_creer_entier(int valeur, int ligne);
ASTNode *ast_creer_reel(double valeur, int ligne);
ASTNode *ast_creer_chaine(char *valeur, int ligne);
ASTNode *ast_creer_booleen(int valeur, int ligne);

/* Affichage structure et liberation memoire */
const char *ast_nom_type(TypeScalaireAST type);
const char *ast_nom_operateur(OperateurAST op);
void ast_afficher(const ASTNode *noeud, FILE *out, int niveau);
void ast_liberer(ASTNode *noeud);

#endif /* AST_H */
