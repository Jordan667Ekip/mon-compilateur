#include<stdio.h>
#include "tokens.h"

extern int yylex(void);
extern int yylineno;
extern char *yytext;

int main(void){
   int tok;
	while((tok= yylex()) !=0){
		printf("LIGne %2d | token=%2d | texte='%s' ", yylineno,tok ,yytext);

		 if(tok == IDENTIFIANT || tok == CHAINE_LIT){
			printf("| valeur=%s", yylval.chaine);
 
			}
		else if(tok == ENTIER_LIT){
			printf("| valeur =%d",yylval.entier);
		}
                 else if(tok== REEL_LIT){
			printf("| valeur=%.2f",yylval.reel);

                 }
		else if(tok == BOOLEEN_LIT){
			printf("| valeur=%s",yylval.booleen ? "Vrai" : "Faux");
		
		}
		printf("\n");

	}
     return 0;
}
