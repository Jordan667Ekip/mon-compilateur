#include "ast.h"
#include <stdlib.h>
#include <string.h>

char *ast_dupliquer_chaine(const char *src) {
    size_t len;
    char *copie;
    if (!src) {
        return NULL;
    }
    len = strlen(src);
    copie = (char *)malloc(len + 1);
    if (!copie) {
        fprintf(stderr, "Erreur fatale : echec d'allocation memoire\n");
        exit(EXIT_FAILURE);
    }
    memcpy(copie, src, len + 1);
    return copie;
}

static ASTNode *ast_allouer(NatureNoeudAST nature, int ligne) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (!n) {
        fprintf(stderr, "Erreur fatale : echec d'allocation AST\n");
        exit(EXIT_FAILURE);
    }
    n->nature = nature;
    n->ligne = ligne;
    return n;
}

ASTNode *ast_ajouter_fin(ASTNode *liste, ASTNode *element) {
    ASTNode *courant;
    if (!element) {
        return liste;
    }
    if (!liste) {
        return element;
    }
    courant = liste;
    while (courant->suivant) {
        courant = courant->suivant;
    }
    courant->suivant = element;
    return liste;
}

ASTNode *ast_creer_programme(char *nom, ASTNode *decls, ASTNode *instrs, int ligne) {
    ASTNode *n = ast_allouer(AST_PROGRAMME, ligne);
    n->u.programme.nom = nom;
    n->u.programme.declarations = decls;
    n->u.programme.instructions = instrs;
    return n;
}

ASTNode *ast_creer_decl_scalaire(ASTNode *idents, TypeScalaireAST type, int ligne) {
    ASTNode *n = ast_allouer(AST_DECL_SCALAIRE, ligne);
    n->u.declaration.identifiants = idents;
    n->u.declaration.type_scalaire = type;
    n->u.declaration.taille_tableau = 0;
    return n;
}

ASTNode *ast_creer_decl_tableau(ASTNode *idents, int taille, TypeScalaireAST type, int ligne) {
    ASTNode *n = ast_allouer(AST_DECL_TABLEAU, ligne);
    n->u.declaration.identifiants = idents;
    n->u.declaration.type_scalaire = type;
    n->u.declaration.taille_tableau = taille;
    return n;
}

ASTNode *ast_creer_ident(char *nom, int ligne) {
    ASTNode *n = ast_allouer(AST_IDENT, ligne);
    n->u.ident.nom = nom;
    return n;
}

ASTNode *ast_creer_lvalue_var(char *nom, int ligne) {
    ASTNode *n = ast_allouer(AST_LVALUE_VAR, ligne);
    n->u.lvalue.nom = nom;
    n->u.lvalue.indice = NULL;
    return n;
}

ASTNode *ast_creer_lvalue_tab(char *nom, ASTNode *indice, int ligne) {
    ASTNode *n = ast_allouer(AST_LVALUE_TAB, ligne);
    n->u.lvalue.nom = nom;
    n->u.lvalue.indice = indice;
    return n;
}

ASTNode *ast_creer_affectation(ASTNode *cible, ASTNode *valeur, int ligne) {
    ASTNode *n = ast_allouer(AST_AFFECTATION, ligne);
    n->u.affectation.cible = cible;
    n->u.affectation.valeur = valeur;
    return n;
}

ASTNode *ast_creer_lecture(ASTNode *cible, int ligne) {
    ASTNode *n = ast_allouer(AST_LECTURE, ligne);
    n->u.lecture.cible = cible;
    return n;
}

ASTNode *ast_creer_ecrire(ASTNode *expressions, int ligne) {
    ASTNode *n = ast_allouer(AST_ECRIRE, ligne);
    n->u.ecrire.expressions = expressions;
    return n;
}

ASTNode *ast_creer_pour(char *compteur, ASTNode *debut, ASTNode *fin,
                        ASTNode *pas, ASTNode *corps, int ligne) {
    ASTNode *n = ast_allouer(AST_BOUCLE_POUR, ligne);
    n->u.pour.compteur = compteur;
    n->u.pour.debut = debut;
    n->u.pour.fin = fin;
    n->u.pour.pas = pas;
    n->u.pour.corps = corps;
    return n;
}

ASTNode *ast_creer_tantque(ASTNode *condition, ASTNode *corps, int ligne) {
    ASTNode *n = ast_allouer(AST_BOUCLE_TANT_QUE, ligne);
    n->u.tantque.condition = condition;
    n->u.tantque.corps = corps;
    return n;
}

ASTNode *ast_creer_repeter(ASTNode *corps, ASTNode *condition_arret, int ligne) {
    ASTNode *n = ast_allouer(AST_BOUCLE_REPETER, ligne);
    n->u.repeter.corps = corps;
    n->u.repeter.condition_arret = condition_arret;
    return n;
}

ASTNode *ast_creer_binop(OperateurAST op, ASTNode *gauche, ASTNode *droite, int ligne) {
    ASTNode *n = ast_allouer(AST_BINOP, ligne);
    n->u.binop.op = op;
    n->u.binop.gauche = gauche;
    n->u.binop.droite = droite;
    return n;
}

ASTNode *ast_creer_unop(OperateurAST op, ASTNode *operande, int ligne) {
    ASTNode *n = ast_allouer(AST_UNOP, ligne);
    n->u.unop.op = op;
    n->u.unop.operande = operande;
    return n;
}

ASTNode *ast_creer_entier(int valeur, int ligne) {
    ASTNode *n = ast_allouer(AST_ENTIER_LIT, ligne);
    n->u.entier = valeur;
    return n;
}

ASTNode *ast_creer_reel(double valeur, int ligne) {
    ASTNode *n = ast_allouer(AST_REEL_LIT, ligne);
    n->u.reel = valeur;
    return n;
}

ASTNode *ast_creer_chaine(char *valeur, int ligne) {
    ASTNode *n = ast_allouer(AST_CHAINE_LIT, ligne);
    n->u.chaine = valeur;
    return n;
}

ASTNode *ast_creer_booleen(int valeur, int ligne) {
    ASTNode *n = ast_allouer(AST_BOOLEEN_LIT, ligne);
    n->u.booleen = valeur;
    return n;
}

const char *ast_nom_type(TypeScalaireAST type) {
    switch (type) {
        case TYPE_AST_ENTIER:  return "Entier";
        case TYPE_AST_REEL:    return "Reel";
        case TYPE_AST_CHAINE:  return "Chaine";
        case TYPE_AST_BOOLEEN: return "Booleen";
        default:               return "?";
    }
}

const char *ast_nom_operateur(OperateurAST op) {
    switch (op) {
        case OP_OU:           return "OU";
        case OP_ET:           return "ET";
        case OP_NON:          return "NON";
        case OP_EGAL:         return "=";
        case OP_DIFF:         return "<>";
        case OP_INF:          return "<";
        case OP_INF_EGAL:     return "<=";
        case OP_SUP:          return ">";
        case OP_SUP_EGAL:     return ">=";
        case OP_PLUS:         return "+";
        case OP_MOINS:        return "-";
        case OP_MULT:         return "*";
        case OP_DIV:          return "/";
        case OP_MOINS_UNAIRE: return "MOINS_UNAIRE";
        default:              return "?";
    }
}

static void ast_indenter(FILE *out, int niveau) {
    int i;
    for (i = 0; i < niveau; ++i) {
        fprintf(out, "  ");
    }
}

static void ast_afficher_idents(const ASTNode *id, FILE *out) {
    while (id) {
        fprintf(out, "%s%s", id->u.ident.nom, id->suivant ? ", " : "");
        id = id->suivant;
    }
}

static void ast_afficher_liste(const ASTNode *c, FILE *out, int niveau) {
    while (c) {
        ast_afficher(c, out, niveau);
        c = c->suivant;
    }
}

void ast_afficher(const ASTNode *n, FILE *out, int niv) {
    if (!n || !out) return;
    ast_indenter(out, niv);
    switch (n->nature) {
        case AST_PROGRAMME:
            fprintf(out, "PROGRAMME %s\n", n->u.programme.nom);
            if (n->u.programme.declarations) {
                ast_indenter(out, niv + 1); fprintf(out, "VARIABLES\n");
                ast_afficher_liste(n->u.programme.declarations, out, niv + 2);
            }
            ast_indenter(out, niv + 1); fprintf(out, "CORPS\n");
            ast_afficher_liste(n->u.programme.instructions, out, niv + 2);
            break;
        case AST_DECL_SCALAIRE:
            fprintf(out, "DECL_SCALAIRE (%s) : ", ast_nom_type(n->u.declaration.type_scalaire));
            ast_afficher_idents(n->u.declaration.identifiants, out);
            fprintf(out, "\n");
            break;
        case AST_DECL_TABLEAU:
            fprintf(out, "DECL_TABLEAU (%s[%d]) : ",
                    ast_nom_type(n->u.declaration.type_scalaire), n->u.declaration.taille_tableau);
            ast_afficher_idents(n->u.declaration.identifiants, out);
            fprintf(out, "\n");
            break;
        case AST_IDENT:
            fprintf(out, "IDENT(%s)\n", n->u.ident.nom);
            break;
        case AST_LVALUE_VAR:
            fprintf(out, "VAR(%s)\n", n->u.lvalue.nom);
            break;
        case AST_LVALUE_TAB:
            fprintf(out, "TAB(%s)\n", n->u.lvalue.nom);
            ast_afficher(n->u.lvalue.indice, out, niv + 1);
            break;
        case AST_AFFECTATION:
            fprintf(out, "AFFECTATION\n");
            ast_afficher(n->u.affectation.cible, out, niv + 1);
            ast_afficher(n->u.affectation.valeur, out, niv + 1);
            break;
        case AST_LECTURE:
            fprintf(out, "LIRE\n");
            ast_afficher(n->u.lecture.cible, out, niv + 1);
            break;
        case AST_ECRIRE:
            fprintf(out, "ECRIRE\n");
            ast_afficher_liste(n->u.ecrire.expressions, out, niv + 1);
            break;
        case AST_BOUCLE_POUR:
            fprintf(out, "BOUCLE_POUR (compteur=%s)\n", n->u.pour.compteur);
            ast_indenter(out, niv + 1); fprintf(out, "DEBUT_BORNE\n");
            ast_afficher(n->u.pour.debut, out, niv + 2);
            ast_indenter(out, niv + 1); fprintf(out, "FIN_BORNE\n");
            ast_afficher(n->u.pour.fin, out, niv + 2);
            if (n->u.pour.pas) {
                ast_indenter(out, niv + 1); fprintf(out, "PAS\n");
                ast_afficher(n->u.pour.pas, out, niv + 2);
            }
            ast_indenter(out, niv + 1); fprintf(out, "FAIRE\n");
            ast_afficher_liste(n->u.pour.corps, out, niv + 2);
            break;
        case AST_BOUCLE_TANT_QUE:
            fprintf(out, "BOUCLE_TANT_QUE\n");
            ast_indenter(out, niv + 1); fprintf(out, "CONDITION\n");
            ast_afficher(n->u.tantque.condition, out, niv + 2);
            ast_indenter(out, niv + 1); fprintf(out, "FAIRE\n");
            ast_afficher_liste(n->u.tantque.corps, out, niv + 2);
            break;
        case AST_BOUCLE_REPETER:
            fprintf(out, "BOUCLE_REPETER\n");
            ast_indenter(out, niv + 1); fprintf(out, "CORPS\n");
            ast_afficher_liste(n->u.repeter.corps, out, niv + 2);
            ast_indenter(out, niv + 1); fprintf(out, "JUSQUA\n");
            ast_afficher(n->u.repeter.condition_arret, out, niv + 2);
            break;
        case AST_BINOP:
            fprintf(out, "BINOP(%s)\n", ast_nom_operateur(n->u.binop.op));
            ast_afficher(n->u.binop.gauche, out, niv + 1);
            ast_afficher(n->u.binop.droite, out, niv + 1);
            break;
        case AST_UNOP:
            fprintf(out, "UNOP(%s)\n", ast_nom_operateur(n->u.unop.op));
            ast_afficher(n->u.unop.operande, out, niv + 1);
            break;
        case AST_ENTIER_LIT:  fprintf(out, "ENTIER(%d)\n", n->u.entier); break;
        case AST_REEL_LIT:    fprintf(out, "REEL(%g)\n", n->u.reel); break;
        case AST_CHAINE_LIT:  fprintf(out, "CHAINE(%s)\n", n->u.chaine); break;
        case AST_BOOLEEN_LIT: fprintf(out, "BOOLEEN(%s)\n", n->u.booleen ? "Vrai" : "Faux"); break;
    }
}

void ast_liberer(ASTNode *noeud) {
    ASTNode *suiv;
    while (noeud) {
        suiv = noeud->suivant;
        switch (noeud->nature) {
            case AST_PROGRAMME:
                free(noeud->u.programme.nom);
                ast_liberer(noeud->u.programme.declarations);
                ast_liberer(noeud->u.programme.instructions);
                break;
            case AST_DECL_SCALAIRE:
            case AST_DECL_TABLEAU:
                ast_liberer(noeud->u.declaration.identifiants);
                break;
            case AST_IDENT:
                free(noeud->u.ident.nom);
                break;
            case AST_LVALUE_VAR:
            case AST_LVALUE_TAB:
                free(noeud->u.lvalue.nom);
                ast_liberer(noeud->u.lvalue.indice);
                break;
            case AST_AFFECTATION:
                ast_liberer(noeud->u.affectation.cible);
                ast_liberer(noeud->u.affectation.valeur);
                break;
            case AST_LECTURE:
                ast_liberer(noeud->u.lecture.cible);
                break;
            case AST_ECRIRE:
                ast_liberer(noeud->u.ecrire.expressions);
                break;
            case AST_BOUCLE_POUR:
                free(noeud->u.pour.compteur);
                ast_liberer(noeud->u.pour.debut);
                ast_liberer(noeud->u.pour.fin);
                ast_liberer(noeud->u.pour.pas);
                ast_liberer(noeud->u.pour.corps);
                break;
            case AST_BOUCLE_TANT_QUE:
                ast_liberer(noeud->u.tantque.condition);
                ast_liberer(noeud->u.tantque.corps);
                break;
            case AST_BOUCLE_REPETER:
                ast_liberer(noeud->u.repeter.corps);
                ast_liberer(noeud->u.repeter.condition_arret);
                break;
            case AST_BINOP:
                ast_liberer(noeud->u.binop.gauche);
                ast_liberer(noeud->u.binop.droite);
                break;
            case AST_UNOP:
                ast_liberer(noeud->u.unop.operande);
                break;
            case AST_CHAINE_LIT:
                free(noeud->u.chaine);
                break;
            case AST_ENTIER_LIT:
            case AST_REEL_LIT:
            case AST_BOOLEEN_LIT:
                break;
        }
        free(noeud);
        noeud = suiv;
    }
}

