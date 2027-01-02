/*
 * src/main.c — Pilote de l'analyseur syntaxique (Projet 3 : Boucles et Tableaux)
 * Usage :
 *   ./compilateur [--ast] [-q|--quiet] [fichier.algo]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

extern int yyparse(void);
extern int yylex_destroy(void);
extern FILE *yyin;
extern int yylineno;
extern ASTNode *ast_racine;
extern int nb_erreurs_lexicales;
extern int nb_erreurs_syntaxiques;

static void afficher_aide(const char *prog) {
    fprintf(stdout,
            "Usage : %s [--ast] [-q|--quiet] [fichier.algo]\n"
            "  --ast        Afficher l'Arbre Syntaxique Abstrait (AST) reconnu\n"
            "  -q, --quiet  Mode silencieux en cas de succes\n"
            "  -h, --help   Afficher cette aide\n",
            prog);
}

int main(int argc, char **argv) {
    int afficher_arbre = 0;
    int silencieux = 0;
    const char *chemin_fichier = NULL;
    int i;
    int code_parse;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--ast") == 0) {
            afficher_arbre = 1;
        } else if (strcmp(argv[i], "-q") == 0 || strcmp(argv[i], "--quiet") == 0) {
            silencieux = 1;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            afficher_aide(argv[0]);
            return EXIT_SUCCESS;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Option inconnue : '%s'\n", argv[i]);
            afficher_aide(argv[0]);
            return 2;
        } else if (!chemin_fichier) {
            chemin_fichier = argv[i];
        } else {
            fprintf(stderr, "Trop de fichiers specifies : '%s'\n", argv[i]);
            return 2;
        }
    }

    if (chemin_fichier) {
        yyin = fopen(chemin_fichier, "rb");
        if (!yyin) {
            fprintf(stderr, "Erreur : impossible d'ouvrir le fichier '%s'\n", chemin_fichier);
            return 2;
        }
    } else {
        yyin = stdin;
    }

    yylineno = 1;
    nb_erreurs_lexicales = 0;
    nb_erreurs_syntaxiques = 0;
    ast_racine = NULL;

    code_parse = yyparse();

    if (chemin_fichier && yyin) {
        fclose(yyin);
    }
    yylex_destroy();

    if (code_parse != 0 || nb_erreurs_syntaxiques > 0 || nb_erreurs_lexicales > 0) {
        fprintf(stderr,
                "Echec de l'analyse (%d erreur(s) lexicale(s), %d erreur(s) syntaxique(s)).\n",
                nb_erreurs_lexicales, nb_erreurs_syntaxiques);
        ast_liberer(ast_racine);
        ast_racine = NULL;
        return EXIT_FAILURE;
    }

    if (!silencieux) {
        printf("Analyse syntaxique reussie : programme '%s' valide.\n",
               (ast_racine && ast_racine->u.programme.nom) ? ast_racine->u.programme.nom : "?");
    }

    if (afficher_arbre && ast_racine) {
        ast_afficher(ast_racine, stdout, 0);
    }

    ast_liberer(ast_racine);
    ast_racine = NULL;
    return EXIT_SUCCESS;
}
