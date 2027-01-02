%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tokens.h"

int nb_erreurs_lexicales = 0;

#ifdef LEXER_STANDALONE
YYSTYPE yylval;
#endif

static char *lexer_strdup(const char *src) {
    size_t len = strlen(src);
    char *copie = (char *)malloc(len + 1);
    if (!copie) {
        fprintf(stderr, "Erreur fatale : echec d'allocation lexicale\n");
        exit(EXIT_FAILURE);
    }
    memcpy(copie, src, len + 1);
    return copie;
}
%}

%option noyywrap
%option yylineno
%option case-insensitive
%option nounput
%option noinput
%option never-interactive

/* Reconnaissance des 46 terminaux T de docs/grammaire.txt */

%%

"\xef\xbb\xbf"                      { /* ignorer un eventuel BOM UTF-8 en debut de fichier */ }
[ \t\r\n]+                          { /* ignorer espaces et sauts de ligne (LF et CRLF) */ }
"//"[^\n]*                          { /* ignorer commentaires monolignes */ }

"Algorithme"                        { return ALGORITHME; }
"Variables"                         { return VARIABLES; }
"Debut"|"D"("\xc3\xa9"|"\xc3\x89")"but" { return DEBUT; }
"Fin"                               { return FIN; }
"Tableau"                           { return TABLEAU; }
"De"                                { return DE; }
"Entier"                            { return TYPE_ENTIER; }
"Reel"|"R"("\xc3\xa9"|"\xc3\x89")"el" { return TYPE_REEL; }
"Chaine"|"Cha"("\xc3\xae"|"\xc3\x8e")"ne" { return TYPE_CHAINE; }
"Booleen"|"Bool"("\xc3\xa9"|"\xc3\x89")"en" { return TYPE_BOOLEEN; }
"Pour"                              { return POUR; }
"Jusqu"("A"|"\xc3\xa0"|"\xc3\x80")  { return JUSQUA; }
"Faire"                             { return FAIRE; }
"FinPour"                           { return FIN_POUR; }
"Pas"                               { return PAS; }
"TantQue"                           { return TANT_QUE; }
"FinTantQue"                        { return FIN_TANT_QUE; }
"Repeter"|"R"("\xc3\xa9"|"\xc3\x89")"p"("\xc3\xa9"|"\xc3\x89")"ter" { return REPETER; }
"Lire"                              { return LIRE; }
"Ecrire"|("\xc3\x89"|"\xc3\xa9")"crire" { return ECRIRE; }
"Et"                                { return ET; }
"Ou"                                { return OU; }
"Non"                               { return NON; }

"<-"                                { return AFFECTATION; }
"<="                                { return INF_EGAL; }
">="                                { return SUP_EGAL; }
"<>"                                { return DIFF; }
"<"                                 { return INF; }
">"                                 { return SUP; }
"="                                 { return EGAL; }
"+"                                 { return PLUS; }
"-"                                 { return MOINS; }
"*"                                 { return MULT; }
"/"                                 { return DIV; }
"["                                 { return CROCHET_OUVRANT; }
"]"                                 { return CROCHET_FERMANT; }
"("                                 { return PAREN_OUVRANTE; }
")"                                 { return PAREN_FERMANTE; }
";"                                 { return POINT_VIRGULE; }
":"                                 { return DEUX_POINTS; }
","                                 { return VIRGULE; }

"Vrai"|"Faux"                       {
                                        yylval.booleen = (yytext[0] == 'V' || yytext[0] == 'v');
                                        return BOOLEEN_LIT;
                                    }

[0-9]+"."[0-9]+                     { yylval.reel   = atof(yytext); return REEL_LIT; }
[0-9]+                              { yylval.entier = atoi(yytext); return ENTIER_LIT; }
\"[^"\r\n]*\"                       { yylval.chaine = lexer_strdup(yytext); return CHAINE_LIT; }
\"[^"\r\n]*                         {
                                        nb_erreurs_lexicales++;
                                        fprintf(stderr, "Ligne %d : chaine non fermee '%s'\n", yylineno, yytext);
                                    }

[a-zA-Z_][a-zA-Z0-9_]*              { yylval.chaine = lexer_strdup(yytext); return IDENTIFIANT; }

.                                   {
                                        nb_erreurs_lexicales++;
                                        fprintf(stderr, "Ligne %d : caractere illegal '%s'\n", yylineno, yytext);
                                    }

%%

