#include <stdio.h>
#include <stdlib.h>
#include "tokens.h"

extern int yylex(void);
extern int yylex_destroy(void);
extern int yylineno;
extern char *yytext;
extern FILE *yyin;
extern int nb_erreurs_lexicales;

int main(int argc, char **argv) {
    int tok;

    if (argc > 1) {
        yyin = fopen(argv[1], "rb");
        if (!yyin) {
            fprintf(stderr, "Impossible d'ouvrir '%s'\n", argv[1]);
            return EXIT_FAILURE;
        }
    }

    while ((tok = yylex()) != 0) {
        printf("LIGne %2d | token=%3d | texte='%s' ", yylineno, tok, yytext);

        if (tok == IDENTIFIANT || tok == CHAINE_LIT) {
            printf("| valeur=%s", yylval.chaine);
            free(yylval.chaine);
        } else if (tok == ENTIER_LIT) {
            printf("| valeur =%d", yylval.entier);
        } else if (tok == REEL_LIT) {
            printf("| valeur=%.2f", yylval.reel);
        } else if (tok == BOOLEEN_LIT) {
            printf("| valeur=%s", yylval.booleen ? "Vrai" : "Faux");
        }
        printf("\n");
    }

    if (argc > 1 && yyin) {
        fclose(yyin);
    }
    yylex_destroy();

    return (nb_erreurs_lexicales == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

