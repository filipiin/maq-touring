#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Interface de linha de comando e suíte de testes do simulador.

Exemplos:
    python main.py --listar
    python main.py anbncn aaabbbccc
    python main.py anbncn aaabbbccc --passo-a-passo
    python main.py soma-unaria "111+11"
    python main.py --testes
"""
import argparse
import sys

from maquinas import MAQUINAS

# ---------------------------------------------------------------------
# Suíte de testes: (máquina, entrada, deve_aceitar, fita_esperada ou None)
# ---------------------------------------------------------------------
CASOS = [
    # --- M1: a^n b^n c^n ---
    ("anbncn", "abc",         True,  "XYZ"),
    ("anbncn", "aabbcc",      True,  "XXYYZZ"),
    ("anbncn", "aaabbbccc",   True,  "XXXYYYZZZ"),
    ("anbncn", "",            False, None),
    ("anbncn", "abcc",        False, None),
    ("anbncn", "aabbc",       False, None),
    ("anbncn", "aabbbcc",     False, None),
    ("anbncn", "abcabc",      False, None),
    ("anbncn", "ac",          False, None),

    # --- M2: palíndromos ---
    ("palindromo", "",        True,  ""),
    ("palindromo", "a",       True,  ""),
    ("palindromo", "aa",      True,  ""),
    ("palindromo", "abba",    True,  ""),
    ("palindromo", "aabaa",   True,  ""),
    ("palindromo", "abab",    False, None),
    ("palindromo", "ab",      False, None),
    ("palindromo", "aab",     False, None),

    # --- M3: soma unária ---
    ("soma-unaria", "111+11",  True, "11111"),
    ("soma-unaria", "1+1",     True, "11"),
    ("soma-unaria", "1111+1",  True, "11111"),
    ("soma-unaria", "+",       True, ""),
    ("soma-unaria", "1+",      True, "1"),
    ("soma-unaria", "+1",      True, "1"),
    ("soma-unaria", "111",     False, None),

    # --- M4: incremento binário ---
    ("incremento-binario", "0",      True, "1"),
    ("incremento-binario", "1",      True, "10"),
    ("incremento-binario", "1011",   True, "1100"),
    ("incremento-binario", "111",    True, "1000"),
    ("incremento-binario", "100111", True, "101000"),

    # --- M5: igualdade w1#w2 ---
    ("igualdade", "#",         True,  "#YY"),
    ("igualdade", "a#a",       True,  "X#Y"),
    ("igualdade", "ab#ab",     True,  "XX#YY"),
    ("igualdade", "abab#abab", True,  "XXXX#YYYY"),
    ("igualdade", "ab#ba",     False, None),
    ("igualdade", "ab#a",      False, None),
    ("igualdade", "a#ab",      False, None),
    ("igualdade", "",          False, None),
]


def executar_testes() -> int:
    falhas = 0
    print(f"{'MÁQUINA':<20}{'ENTRADA':<14}{'ESPERADO':<10}{'OBTIDO':<10}{'FITA':<18}RESULTADO")
    print("-" * 86)
    for nome, entrada, esperado, fita_esperada in CASOS:
        maquina = MAQUINAS[nome]
        res = maquina.simular(entrada)
        ok = res.aceita == esperado
        if ok and fita_esperada is not None:
            ok = res.fita == fita_esperada
        if not ok:
            falhas += 1
        print(f"{nome:<20}{entrada or 'ε':<14}"
              f"{'aceita' if esperado else 'rejeita':<10}"
              f"{'aceita' if res.aceita else 'rejeita':<10}"
              f"{res.fita or 'ε':<18}{'OK' if ok else 'FALHA'}")

    total = len(CASOS)
    print("-" * 86)
    print(f"{total - falhas}/{total} casos aprovados.")
    if falhas:
        print(f"{falhas} caso(s) divergente(s) — verifique as tabelas de transição.")
    return 1 if falhas else 0


def main() -> int:
    p = argparse.ArgumentParser(
        description="Simulador de Máquina de Turing — Projeto LFA",
        formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("maquina", nargs="?", help="nome da máquina (ver --listar)")
    p.add_argument("entrada", nargs="?", default="", help="cadeia de entrada")
    p.add_argument("--listar", "-l", action="store_true", help="lista as máquinas")
    p.add_argument("--passo-a-passo", "-v", action="store_true",
                   help="exibe a configuração instantânea a cada transição")
    p.add_argument("--limite", type=int, default=200_000)
    p.add_argument("--testes", "-t", action="store_true", help="executa a suíte de testes")
    args = p.parse_args()

    if args.testes:
        return executar_testes()

    if args.listar or not args.maquina:
        print("Máquinas disponíveis:\n")
        for nome, m in MAQUINAS.items():
            print(f"  {nome:<22}{m.descricao}")
            print(f"  {'':<22}Q = {sorted(m.Q)}")
            print(f"  {'':<22}Σ = {sorted(m.Sigma)}   Γ = {sorted(m.Gamma)}\n")
        return 0

    if args.maquina not in MAQUINAS:
        print(f"máquina desconhecida: {args.maquina!r}", file=sys.stderr)
        return 2

    m = MAQUINAS[args.maquina]
    print(f"MT: {m.nome} — {m.descricao}")
    print(f"Entrada: {args.entrada or 'ε'}\n")

    res = m.simular(args.entrada, limite_passos=args.limite, registrar=args.passo_a_passo)

    if args.passo_a_passo:
        for p_ in res.historico:
            print(f"passo {p_.indice:>3}: δ({p_.estado}, '{p_.lido}') "
                  f"= ({p_.destino}, '{p_.escreve}', {p_.movimento})")
            print(p_.visual + "\n")

    print(f"Estado final : {res.estado_final}")
    print(f"Resultado    : {'ACEITA' if res.aceita else 'REJEITA'}  ({res.motivo})")
    print(f"Passos       : {res.passos}")
    print(f"Fita final   : {res.fita or 'ε'}")
    return 0 if res.aceita else 1


if __name__ == "__main__":
    sys.exit(main())