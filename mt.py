#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Motor de simulação de Máquina de Turing determinística.
Fita única, ilimitada à esquerda e à direita, representada por dicionário esparso.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Dict, Iterable, List, Set, Tuple

BRANCO = "_"


@dataclass(frozen=True)
class Transicao:
    """δ(q, a) = (q', b, D)  com D ∈ {'L','R'}."""
    destino: str
    escreve: str
    movimento: str


@dataclass
class Passo:
    """Registro de uma configuração instantânea, para o modo passo a passo."""
    indice: int
    estado: str
    lido: str
    escreve: str
    movimento: str
    destino: str
    cabecote: int
    visual: str


@dataclass
class Resultado:
    aceita: bool
    fita: str
    passos: int
    estado_final: str
    motivo: str
    historico: List[Passo] = field(default_factory=list)


def montar_delta(regras: Iterable[Tuple[str, str, str, str, str]]):
    """
    Converte uma lista de tuplas (origem, lido, destino, escreve, movimento)
    em um dicionário de transição. Levanta erro se houver ambiguidade —
    garantindo que a máquina construída seja de fato DETERMINÍSTICA.
    """
    delta: Dict[Tuple[str, str], Transicao] = {}
    for origem, lido, destino, escreve, movimento in regras:
        if movimento not in ("L", "R"):
            raise ValueError(f"movimento inválido: {movimento!r}")
        chave = (origem, lido)
        if chave in delta:
            raise ValueError(f"δ({chave[0]}, {chave[1]!r}) duplicada — MT não determinística")
        delta[chave] = Transicao(destino, escreve, movimento)
    return delta


class MaquinaTuring:
    """
    MT = (Q, Σ, Γ, δ, q0, q_aceita, q_rejeita)

    δ é uma função PARCIAL: quando δ(q, a) não está definida, a máquina
    rejeita (convenção clássica de parada imediata). Isso evita a
    necessidade de um estado-sumidouro explícito para cada símbolo.
    """

    def __init__(self, nome, descricao, estados, sigma, gamma, delta,
                 q0, q_aceita, q_rejeita, branco=BRANCO):
        self.nome = nome
        self.descricao = descricao
        self.Q: Set[str] = set(estados) | {q0, q_aceita, q_rejeita}
        self.Sigma: Set[str] = set(sigma)
        self.Gamma: Set[str] = set(gamma) | {branco}
        self.delta = delta
        self.q0, self.q_aceita, self.q_rejeita = q0, q_aceita, q_rejeita
        self.branco = branco

        # sanidade: Σ ⊂ Γ e símbolos de transição pertencem a Γ
        if not self.Sigma <= self.Gamma:
            raise ValueError("Σ deve estar contido em Γ")
        for (q, a), t in self.delta.items():
            if a not in self.Gamma or t.escreve not in self.Gamma:
                raise ValueError(f"símbolo fora de Γ em δ({q}, {a!r})")
            if t.destino not in self.Q:
                raise ValueError(f"estado desconhecido: {t.destino}")

    # ---------- visualização da fita ----------
    def _limites(self, fita, cabecote):
        ocupadas = [i for i, v in fita.items() if v != self.branco]
        lo = min(ocupadas + [cabecote]) - 1
        hi = max(ocupadas + [cabecote]) + 1
        return lo, hi

    def fita_como_texto(self, fita):
        ocupadas = [i for i, v in fita.items() if v != self.branco]
        if not ocupadas:
            return ""
        lo, hi = min(ocupadas), max(ocupadas)
        return "".join(fita.get(i, self.branco) for i in range(lo, hi + 1))

    def desenhar(self, fita, cabecote):
        lo, hi = self._limites(fita, cabecote)
        simbolos = [fita.get(i, self.branco) for i in range(lo, hi + 1)]
        marcas = ["^" if i == cabecote else " " for i in range(lo, hi + 1)]
        return "| " + " ".join(simbolos) + " |\n  " + " ".join(marcas)

    # ---------- simulação ----------
    def simular(self, entrada: str, limite_passos: int = 200_000, registrar: bool = False) -> Resultado:
        # 1) validação da entrada contra Σ
        fora = sorted({c for c in entrada if c not in self.Sigma})
        if fora:
            return Resultado(False, entrada, 0, self.q0,
                             f"entrada inválida: símbolo(s) {', '.join(fora)} fora de Σ")

        # 2) configuração inicial: (q0, w, cabeçote na posição 0)
        fita = {i: c for i, c in enumerate(entrada)}
        cabecote, estado, passos = 0, self.q0, 0
        historico: List[Passo] = []

        # 3) ciclo de execução
        while estado not in (self.q_aceita, self.q_rejeita):
            if passos >= limite_passos:
                return Resultado(False, self.fita_como_texto(fita), passos, estado,
                                 "limite de passos atingido (possível laço infinito)", historico)

            simbolo = fita.get(cabecote, self.branco)
            t = self.delta.get((estado, simbolo))

            if t is None:
                return Resultado(False, self.fita_como_texto(fita), passos, estado,
                                 f"δ({estado}, '{simbolo}') indefinida → rejeição", historico)

            if registrar:
                historico.append(Passo(passos + 1, estado, simbolo, t.escreve,
                                       t.movimento, t.destino, cabecote,
                                       self.desenhar(fita, cabecote)))

            fita[cabecote] = t.escreve          # 3a) escreve
            cabecote += 1 if t.movimento == "R" else -1   # 3b) move cabeçote
            estado = t.destino                  # 3c) muda de estado
            passos += 1

        aceita = estado == self.q_aceita
        motivo = "atingiu estado de aceitação" if aceita else "atingiu estado de rejeição"
        return Resultado(aceita, self.fita_como_texto(fita), passos, estado, motivo, historico)