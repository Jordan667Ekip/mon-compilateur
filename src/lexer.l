%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tokens.h"

union YYSTYPE yylval;
%}

%option noyywrap
%option case-insensitive

/* reconnaissance des tokens*/

%%
[ \t\r]+ {/*ignorer les espaces */}
\n  { yylineno++;}

"Algorithme" { return  ALGORITHME ;}
"Variables"  { return VARIABLES ;}
"Debut"   { return DEBUT;}                                                                                                             


"Fin"           { return FIN; }
"Tableau"       { return TABLEAU; }
"De"            { return DE; }
"Entier"        { return TYPE_ENTIER; }
"Reel"          { return TYPE_REEL; }
"Chaine"        { return TYPE_CHAINE; }
"Booleen"       { return TYPE_BOOLEEN; }
"Pour"          { return POUR; }
"JusquA"        { return JUSQUA; }
"Faire"         { return FAIRE; }
"FinPour"       { return FIN_POUR; }
"Pas"           { return PAS; }
"TantQue"       { return TANT_QUE; }
"FinTantQue"    { return FIN_TANT_QUE; }
"Repeter"       { return REPETER; }
"Lire"          { return LIRE; }
"Ecrire"        { return ECRIRE; }
"Et"            { return ET; }
"Ou"            { return OU; }
"Non"           { return NON; }

"<-"            { return AFFECTATION; }
"<="            { return INF_EGAL; }
">="            { return SUP_EGAL; }
"<>"            { return DIFF; }
"<"             { return INF; }
">"             { return SUP; }
"="             { return EGAL; }
"+"             { return PLUS; }
"-"             { return MOINS; }
"*"             { return MULT; }
"/"             { return DIV; }
"["             { return CROCHET_OUVRANT; }
"]"             { return CROCHET_FERMANT; }
"("             { return PAREN_OUVRANTE; }
")"             { return PAREN_FERMANTE; }
";"             { return POINT_VIRGULE; }
":"             { return DEUX_POINTS; }
","             { return VIRGULE; }

"Vrai"|"Faux"   { yylval.booleen = (yytext[0]=='V'); return BOOLEEN_LIT; }

[0-9]+"."[0-9]+ { yylval.reel   = atof(yytext); return REEL_LIT; }
[0-9]+          { yylval.entier = atoi(yytext); return ENTIER_LIT; }
\"[^"]*\"       { yylval.chaine = strdup(yytext); return CHAINE_LIT; }

[a-zA-Z_][a-zA-Z0-9_]* { yylval.chaine = strdup(yytext); return IDENTIFIANT; }

.               { fprintf(stderr, "Ligne %d : caractere illegal '%s'\n", yylineno, yytext); }

%%

int yyerror(const char *msg) {
    fprintf(stderr, "Erreur lexicale ligne %d : %s\n", yylineno, msg);
    return 0;
}


