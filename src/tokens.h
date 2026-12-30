#ifndef TOKENS_H
#define TOKENS_H

/*structure du programme*/
 
#define ALGORITHME   1
#define VARIABLES    2
#define DEBUT        3
#define  FIN         4

#define  TABLEAU    5
#define  DE         6
#define  TYPE_ENTIER 7
#define  TYPE_REEL   8 
#define  TYPE_CHAINE 9
#define  TYPE_BOOLEEN 10


#define  POUR    11
#define  JUSQUA  12 

#define  FAIRE  13
#define  FIN_POUR 14 

#define  PAS   15
#define  TANT_QUE 16 

#define  FIN_TANT_QUE 17
#define  REPETER       18

#define  LIRE   19
#define  ECRIRE     20 

#define  ET  21
#define  OU  22 

#define  NON   23


#define  AFFECTATION  24
#define  INF_EGAL        25

#define  SUP_EGAL   26
#define DIFF         27 

#define  INF 28
#define  SUP  29 
#define EGAL 30
#define  PLUS 31
#define  MOINS 32
#define MULT 33
#define DIV 34
#define CROCHET_OUVRANT 35
#define CROCHET_FERMANT 36
#define PAREN_OUVRANTE 37
#define PAREN_FERMANTE 38
#define POINT_VIRGULE 39
#define DEUX_POINTS 40
#define VIRGULE 41

#define IDENTIFIANT 42
#define ENTIER_LIT 43
#define  REEL_LIT 44
#define CHAINE_LIT 45
#define  BOOLEEN_LIT 46

union YYSTYPE {
 int  entier;
double reel;
char *chaine;
int booleen;

};

extern  union YYSTYPE yylval;

#endif

 


