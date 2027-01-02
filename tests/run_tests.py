#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Banc de validation exhaustif multi-plateforme (Linux / macOS / WSL / Windows)
Projet 3 : Boucles et Tableaux — Verification des taches 03, 04 et 05.
"""

import argparse
import glob
import os
import re
import subprocess
import sys
import tempfile

EXPECTED_46_TOKENS = [
    "ALGORITHME", "VARIABLES", "DEBUT", "FIN", "TABLEAU", "DE",
    "TYPE_ENTIER", "TYPE_REEL", "TYPE_CHAINE", "TYPE_BOOLEEN",
    "POUR", "JUSQUA", "FAIRE", "FIN_POUR", "PAS",
    "TANT_QUE", "FIN_TANT_QUE", "REPETER",
    "LIRE", "ECRIRE", "ET", "OU", "NON",
    "AFFECTATION", "INF_EGAL", "SUP_EGAL", "DIFF", "INF", "SUP", "EGAL",
    "PLUS", "MOINS", "MULT", "DIV",
    "CROCHET_OUVRANT", "CROCHET_FERMANT", "PAREN_OUVRANTE", "PAREN_FERMANTE",
    "POINT_VIRGULE", "DEUX_POINTS", "VIRGULE",
    "IDENTIFIANT", "ENTIER_LIT", "REEL_LIT", "CHAINE_LIT", "BOOLEEN_LIT",
]

EXPECTED_INVALID_LINES = {
    "01_sans_mot_cle_algorithme.algo": 2,
    "02_variables_vide.algo": 4,
    "03_tableau_taille_non_litterale.algo": 5,
    "04_lire_expression_non_lvalue.algo": 6,
    "05_ecrire_vide.algo": 4,
    "06_comparaison_chainee.algo": 7,
    "07_finpour_sans_point_virgule.algo": 9,
    "08_pour_compteur_tableau.algo": 7,
    "09_repeter_sans_jusqua.algo": 9,
    "10_parenthese_non_fermee.algo": 6,
    "11_caractere_illegal.algo": 6,
    "12_chaine_non_fermee.algo": 4,
    "13_erreur_lexicale_isolee.algo": 4,
    "14_instructions_apres_fin.algo": 8,
}


class TestRunner:
    def __init__(self, root_dir, compiler_bin, lexer_bin=None):
        self.root = root_dir
        self.compiler = compiler_bin
        self.lexer = lexer_bin
        self.passed = 0
        self.failed = 0

    def check(self, condition, label, detail=""):
        if condition:
            self.passed += 1
            print(f"  [PASS] {label}")
        else:
            self.failed += 1
            msg = f"  [FAIL] {label}"
            if detail:
                msg += f" -> {detail}"
            print(msg)

    def run_cmd(self, args, stdin_bytes=None):
        proc = subprocess.run(
            args,
            cwd=self.root,
            input=stdin_bytes,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        out = proc.stdout.decode("utf-8", "replace").replace("\r\n", "\n")
        err = proc.stderr.decode("utf-8", "replace").replace("\r\n", "\n")
        return proc.returncode, out, err

    def test_static_grammar_contract(self):
        print("\n1. Verification statique de la grammaire, des 46 tokens et de parser.output")
        parser_y = open(os.path.join(self.root, "src", "parser.y"), encoding="utf-8").read()
        lexer_l = open(os.path.join(self.root, "src", "lexer.l"), encoding="utf-8").read()
        doc_md = os.path.join(self.root, "docs", "analyse_syntaxique_theorique.md")
        gram_txt = os.path.join(self.root, "docs", "grammaire.txt")

        self.check(os.path.isfile(gram_txt), "Presence de docs/grammaire.txt")
        self.check(os.path.isfile(doc_md), "Presence de docs/analyse_syntaxique_theorique.md (Tache 04)")
        self.check(bool(re.search(r"^\s*%start\s+programme\b", parser_y, re.M)),
                   "Symbole initial '%start programme' dans src/parser.y")

        missing_parser = [t for t in EXPECTED_46_TOKENS if not re.search(rf"\b{t}\b", parser_y)]
        missing_lexer = [t for t in EXPECTED_46_TOKENS if not re.search(rf"\b{t}\b", lexer_l)]
        self.check(len(missing_parser) == 0,
                   "Les 46 terminaux T sont declares dans src/parser.y",
                   f"manquants={missing_parser}")
        self.check(len(missing_lexer) == 0,
                   "Les 46 terminaux T sont retournes par src/lexer.l",
                   f"manquants={missing_lexer}")

        parser_out = os.path.join(self.root, "parser.output")
        if os.path.isfile(parser_out):
            content = open(parser_out, encoding="utf-8", errors="replace").read()
            has_conflict = ("conflict" in content.lower())
            self.check(not has_conflict,
                       "Rapport Bison parser.output : 0 conflit Shift/Reduce et 0 conflit Reduce/Reduce")

    def test_lexer_all_tokens(self):
        if not self.lexer or not os.path.isfile(self.lexer):
            return
        print("\n2. Verification unitaire de l'analyseur lexical (46 terminaux + valeurs)")
        sample = (
            'Algorithme Variables Début Fin Tableau De Entier Réel Chaîne Booléen\n'
            'Pour JusquA Faire FinPour Pas TantQue FinTantQue Répéter\n'
            'Lire Écrire Et Ou Non <- <= >= <> < > = + - * / [ ] ( ) ; : ,\n'
            'mon_id_1 42 3.25 "bonjour" Vrai vrai Faux FAUX\n'
        ).encode("utf-8")
        rc, out, err = self.run_cmd([self.lexer], stdin_bytes=sample)
        lines = [ln for ln in out.splitlines() if "token=" in ln]
        self.check(rc == 0 and err.strip() == "", "Execution sans erreur de test_lexer sur tous les lexemes", err)
        self.check(len(lines) == 49, f"Nombre exact de jetons reconnus (attendu 49, obtenu {len(lines)})")
        self.check("texte='vrai' | valeur=Vrai" in out, "Booleen minuscule 'vrai' evalue a Vrai")
        self.check("texte='FAUX' | valeur=Faux" in out, "Booleen majuscule 'FAUX' evalue a Faux")
        self.check("texte='42' | valeur =42" in out, "Constante entiere 42 correctement transmise via yylval")
        self.check("texte='3.25' | valeur=3.25" in out, "Constante reelle 3.25 correctement transmise via yylval")
        self.check("texte='\"bonjour\"' | valeur=\"bonjour\"" in out, "Constante chaine transmise via yylval")

    def test_valid_files(self):
        print("\n3. Execution de tous les programmes syntaxiquement valides")
        valid_files = [os.path.join(self.root, "tests", "test.algo")] + sorted(
            glob.glob(os.path.join(self.root, "tests", "valides", "*.algo"))
        )
        for path in valid_files:
            rel = os.path.relpath(path, self.root).replace("\\", "/")
            rc, out, err = self.run_cmd([self.compiler, "--ast", rel])
            self.check(
                rc == 0 and err.strip() == "" and "PROGRAMME " in out,
                f"Programme valide accepte + AST genere : {rel}",
                f"rc={rc}, err={err.strip()}",
            )

    def test_invalid_files(self):
        print("\n4. Execution de tous les programmes invalides (verification du rejet et de la ligne)")
        invalid_files = sorted(glob.glob(os.path.join(self.root, "tests", "invalides", "*.algo")))
        for path in invalid_files:
            name = os.path.basename(path)
            rel = os.path.relpath(path, self.root).replace("\\", "/")
            rc, _out, err = self.run_cmd([self.compiler, "-q", rel])
            expected_line = EXPECTED_INVALID_LINES.get(name)
            line_ok = True
            if expected_line is not None:
                line_ok = bool(re.search(rf"[Ll]igne\s+{expected_line}\b", err))
            self.check(
                rc != 0 and line_ok,
                f"Programme invalide rejete (ligne {expected_line}) : {rel}",
                f"rc={rc}, stderr={err.strip()}",
            )

    def test_ast_priorities_and_constructions(self):
        print("\n5. Verification structurelle de l'AST (priorites, associativites, parentheses, boucles, tableaux)")
        _, ast_arith, _ = self.run_cmd(
            [self.compiler, "--ast", "-q", "tests/valides/06_priorites_arithmetiques.algo"]
        )
        self.check(
            "      VAR(r1)\n      BINOP(+)\n        VAR(a)\n        BINOP(*)\n          VAR(b)\n          VAR(c)" in ast_arith,
            "Priorite * > + : 'a + b * c' -> a + (b * c)",
        )
        self.check(
            "      VAR(r2)\n      BINOP(-)\n        BINOP(-)\n          VAR(a)\n          VAR(b)\n        VAR(c)" in ast_arith,
            "Associativite gauche de - : 'a - b - c' -> (a - b) - c",
        )
        self.check(
            "      VAR(r3)\n      BINOP(*)\n        UNOP(MOINS_UNAIRE)\n          VAR(a)\n        VAR(b)" in ast_arith,
            "Priorite - unaire > * : '-a * b' -> (-a) * b",
        )
        self.check(
            "      VAR(r4)\n      UNOP(MOINS_UNAIRE)\n        UNOP(MOINS_UNAIRE)\n          VAR(a)" in ast_arith,
            "Associativite droite de - unaire : '--a' -> -(-a)",
        )
        self.check(
            "      VAR(r5)\n      BINOP(*)\n        BINOP(/)\n          VAR(a)\n          VAR(b)\n        VAR(c)" in ast_arith,
            "Associativite gauche de / et * : 'a / b * c' -> (a / b) * c",
        )

        _, ast_log, _ = self.run_cmd(
            [self.compiler, "--ast", "-q", "tests/valides/07_priorites_logiques_et_paren.algo"]
        )
        self.check(
            "      VAR(r_paren)\n      BINOP(*)\n        BINOP(+)\n          VAR(a)\n          VAR(b)\n        BINOP(-)\n          VAR(c)\n          VAR(d)" in ast_log,
            "Parentheses arithmetiques : '(a + b) * (c - d)'",
        )
        self.check(
            "      VAR(b1)\n      BINOP(OU)\n        VAR(p)\n        BINOP(ET)\n          VAR(q)\n          VAR(r)" in ast_log,
            "Priorite ET > OU : 'p Ou q Et r' -> p Ou (q Et r)",
        )
        self.check(
            "      VAR(b2)\n      UNOP(NON)\n        BINOP(=)\n          VAR(a)\n          VAR(b)" in ast_log,
            "Priorite comparaison > NON : 'Non a = b' -> Non (a = b)",
        )
        self.check(
            "      VAR(b3)\n      UNOP(NON)\n        UNOP(NON)\n          VAR(p)" in ast_log,
            "Associativite droite de NON : 'Non Non p' -> Non (Non p)",
        )

        _, ast_edge, _ = self.run_cmd(
            [self.compiler, "--ast", "-q", "tests/valides/09_cas_limites_corps_vides_et_accents.algo"]
        )
        self.check(
            "      VAR(ok1)\n      BINOP(OU)\n        BINOP(OU)\n          BOOLEEN(Vrai)\n          BOOLEEN(Vrai)\n        BOOLEEN(Faux)" in ast_edge,
            "Associativite gauche de OU + casse Vrai/vrai/VRAI/Faux",
        )
        self.check(
            "      VAR(ok2)\n      BINOP(ET)\n        BINOP(ET)\n          BOOLEEN(Vrai)\n          BOOLEEN(Faux)\n        BOOLEEN(Faux)" in ast_edge,
            "Associativite gauche de ET + casse Vrai/faux/FAUX",
        )

        _, ast_loops, _ = self.run_cmd(
            [self.compiler, "--ast", "-q", "tests/valides/05_boucles_imbriquees.algo"]
        )
        self.check(
            "DECL_TABLEAU (Entier[10]) : a, b" in ast_loops
            and "BOUCLE_POUR (compteur=i)" in ast_loops
            and "        BOUCLE_TANT_QUE" in ast_loops
            and "            BOUCLE_REPETER" in ast_loops,
            "Triple imbrication POUR -> TANT_QUE -> REPETER et declaration groupee de tableaux",
        )

    def test_cross_platform_encodings_and_cli(self):
        print("\n6. Verification multi-plateforme (LF Linux, CRLF Windows, BOM UTF-8, stdin et CLI)")
        ref_path = os.path.join(self.root, "tests", "valides", "08_algorithme_complet_tableaux.algo")
        raw_lf = open(ref_path, "rb").read().replace(b"\r\n", b"\n")
        raw_crlf = raw_lf.replace(b"\n", b"\r\n")
        raw_bom_crlf = b"\xef\xbb\xbf" + raw_crlf

        rc_stdin, ast_stdin, _ = self.run_cmd([self.compiler, "--ast", "-q"], stdin_bytes=raw_lf)
        with tempfile.TemporaryDirectory(dir=self.root) as tmpd:
            rel_tmp = os.path.relpath(tmpd, self.root).replace("\\", "/")
            f_lf = os.path.join(tmpd, "lf.algo")
            f_crlf = os.path.join(tmpd, "crlf.algo")
            f_bom = os.path.join(tmpd, "bom_crlf.algo")
            open(f_lf, "wb").write(raw_lf)
            open(f_crlf, "wb").write(raw_crlf)
            open(f_bom, "wb").write(raw_bom_crlf)

            rc1, ast1, _ = self.run_cmd([self.compiler, "--ast", "-q", f"{rel_tmp}/lf.algo"])
            rc2, ast2, _ = self.run_cmd([self.compiler, "--ast", "-q", f"{rel_tmp}/crlf.algo"])
            rc3, ast3, _ = self.run_cmd([self.compiler, "--ast", "-q", f"{rel_tmp}/bom_crlf.algo"])

        self.check(
            rc_stdin == 0 and rc1 == 0 and rc2 == 0 and rc3 == 0 and ast_stdin == ast1 == ast2 == ast3,
            "AST strictement identique entre fichier LF (Linux), CRLF (Windows), UTF-8 BOM et flux stdin",
        )

        rc_help, out_help, _ = self.run_cmd([self.compiler, "--help"])
        rc_bad_opt, _, _ = self.run_cmd([self.compiler, "--option-invalide"])
        rc_no_file, _, _ = self.run_cmd([self.compiler, "fichier_inexistant_xyz.algo"])
        self.check(rc_help == 0 and "Usage" in out_help, "Option --help retourne 0")
        self.check(rc_bad_opt == 2, "Option CLI invalide retourne le code 2")
        self.check(rc_no_file == 2, "Fichier introuvable retourne le code 2")

    def test_recursive_boundary_and_stress_cases(self):
        print("\n7. Tests recursifs de robustesse, cas limites supplementaires et test de charge O(1)")
        # 7.1 Indexation imbriquee t[t[t[i + 1] * 2] - 1], parentheses profondes et chaine echappee
        deep_prog = (
            'Algorithme ImbricationProfonde\n'
            'Variables\n'
            '    i, x : Entier;\n'
            '    t : Tableau[10] De Entier;\n'
            'Debut\n'
            '    x <- ((((((1 + 2) * 3) - 4) / 5)));\n'
            '    t[t[t[i + 1] * 2] - 1] <- x;\n'
            '    Ecrire("Citation : \\"ok\\"");\n'
            '    Fin // commentaire en fin de fichier sans retour chariot'
        ).encode("utf-8")
        rc, out, err = self.run_cmd([self.compiler, "--ast", "-q"], stdin_bytes=deep_prog)
        self.check(
            rc == 0 and err.strip() == "" and "TAB(t)\n        BINOP(-)\n          TAB(t)" in out,
            "Indexation imbriquee t[t[t[...]]], parentheses profondes, chaine echappee et EOF sans \\n",
            err,
        )

        # 7.2 Test de charge : 1000 instructions consecutives (preuve pile LALR(1) bornee en O(1))
        body_1000 = "\n".join(f"    x <- x + {k};" for k in range(1000))
        big_prog = f"Algorithme Charge1000\nVariables\n    x : Entier;\nDebut\n{body_1000}\nFin\n".encode("utf-8")
        rc_big, _, err_big = self.run_cmd([self.compiler, "-q"], stdin_bytes=big_prog)
        self.check(rc_big == 0 and err_big.strip() == "", "Test de charge : 1000 instructions reduites sans debordement de pile")

        # 7.3 Micro-cas invalides couvrant chaque frontiere grammaticale restante
        extra_invalids = [
            ("Fichier vide", ""),
            ("Commentaire seul sans programme", "// uniquement un commentaire\n"),
            ("Algorithme sans identifiant", "Algorithme\nDebut\nFin\n"),
            ("Mot-cle Fin manquant (EOF premature)", "Algorithme A\nVariables\n x : Entier;\nDebut\n x <- 1;\n"),
            ("FinTantQue sans point-virgule", "Algorithme A\nVariables\n i:Entier;\nDebut\n TantQue i<3 Faire i<-i+1; FinTantQue\nFin\n"),
            ("Repeter JusquA sans point-virgule", "Algorithme A\nVariables\n i:Entier;\nDebut\n Repeter i<-1; JusquA i=1\nFin\n"),
            ("Indice de tableau vide t[]", "Algorithme A\nVariables\n t:Tableau[5] De Entier;\nDebut\n t[] <- 1;\nFin\n"),
            ("Mot-cle De manquant dans Tableau", "Algorithme A\nVariables\n t:Tableau[5] Entier;\nDebut\nFin\n"),
            ("Mot-cle Faire manquant dans Pour", "Algorithme A\nVariables\n i:Entier;\nDebut\n Pour i<-0 JusquA 5 Ecrire(i); FinPour;\nFin\n"),
            ("Mot-cle Faire manquant dans TantQue", "Algorithme A\nVariables\n i:Entier;\nDebut\n TantQue i<5 i<-i+1; FinTantQue;\nFin\n"),
            ("Operateur binaire * utilise en unaire", "Algorithme A\nVariables\n x:Entier;\nDebut\n x <- *3;\nFin\n"),
            ("Virgule pendante dans declaration", "Algorithme A\nVariables\n a, b, : Entier;\nDebut\nFin\n"),
            ("Virgule pendante dans Ecrire", "Algorithme A\nDebut\n Ecrire(1, );\nFin\n"),
        ]
        for label, src in extra_invalids:
            rc_inv, _, err_inv = self.run_cmd([self.compiler, "-q"], stdin_bytes=src.encode("utf-8"))
            self.check(rc_inv != 0 and len(err_inv.strip()) > 0, f"Rejet cas limite : {label}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bin", default=None, help="Chemin vers l'executable compilateur")
    ap.add_argument("--lexer", default=None, help="Chemin optionnel vers test_lexer")
    args = ap.parse_args()

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    comp = args.bin
    if not comp:
        cand_exe = os.path.join(root, "compilateur.exe")
        cand_elf = os.path.join(root, "compilateur")
        comp = cand_exe if os.path.isfile(cand_exe) else cand_elf

    runner = TestRunner(root, comp, args.lexer)
    runner.test_static_grammar_contract()
    runner.test_lexer_all_tokens()
    runner.test_valid_files()
    runner.test_invalid_files()
    runner.test_ast_priorities_and_constructions()
    runner.test_cross_platform_encodings_and_cli()
    runner.test_recursive_boundary_and_stress_cases()

    print(f"\nBILAN FINAL : {runner.passed} test(s) reussi(s), {runner.failed} echec(s).")
    sys.exit(0 if runner.failed == 0 else 1)


if __name__ == "__main__":
    main()

