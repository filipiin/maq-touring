# Verificador de Frames UART por Máquina de Turing

Simulador em C, sem alocação dinâmica, de uma Máquina de Turing com fita finita
que valida frames de comunicação serial.

---

## 1. O problema

Dois dispositivos conversam por UART. O hardware entrega bytes crus, sem noção
de onde começa ou termina uma mensagem. O frame cria essa fronteira.

| Campo     | Valor  | Função                                        |
|-----------|--------|-----------------------------------------------|
| `SOH`     | 0x01   | início da mensagem                            |
| `LEN`     | 1 byte | quantos bytes de dados vêm a seguir           |
| `PAYLOAD` | n      | os dados                                      |
| `CRC`     | 1 byte | integridade (CRC-8, polinômio 0x07)           |
| `EOT`     | 0x04   | fim da mensagem                               |

```text
01  03  41 42 43  52  04
SOH LEN  A  B  C  CRC EOT
```

O dano relevante não é receber dado errado, é a **dessincronização**: com o `LEN`
corrompido, o receptor consome a quantidade errada de bytes e lê o frame seguinte
como lixo. O sistema não trava — segue operando com dados falsos.

---

## 2. A linguagem formal

Um frame é uma cadeia de bytes. O conjunto dos frames válidos é:

```text
L = { SOH · l · p · c · EOT  |  |p| = l  e  c = CRC(p) }
```

Três condições simultâneas: delimitadores corretos, `|p| = l` e checksum válido.

### O limite teórico, declarado com honestidade

Como `LEN` é **um byte**, `l ≤ 255`, logo todo frame tem no máximo 259 bytes.
A linguagem é um conjunto **finito** — e toda linguagem finita é regular. Um
autômato finito com estados suficientes reconhece `L`, e um autômato com pilha
também.

Isso significa que, para **este** protocolo, a Máquina de Turing **não é
formalmente necessária**. Ela é usada por três razões de engenharia:

- é o mesmo motor genérico que executa qualquer tupla `(Q, Σ, Γ, δ, q0, qa, qr)`;
- a fita permite reescrever células, o que simplifica a contagem e o CRC;
- o custo de fita é analisável, o que conecta o modelo à restrição de hardware.

Para tornar a Máquina de Turing obrigatória, o comprimento precisa ser
**ilimitado** — `LEN` em unário ou em dígitos decimais. Apenas acrescentar um
segundo ou terceiro bloco **não basta** enquanto o comprimento continuar limitado
a um byte.

---

## 3. Como a máquina valida

Quatro fases, em ordem obrigatória:

**1. Ancora o início.** `Q0` confere o `SOH` na primeira célula e o marca.

**2. Localiza o fim.** `Q_SKIP` caminha à direita até o branco **depois** do `EOT`.
Isso funciona mesmo que o payload contenha `0x04`, porque a referência é a célula
vazia, não o valor do byte.

**3. Confere o CRC.** De trás para frente, marca o `EOT` e o CRC, lê o `LEN`,
calcula o CRC sobre o payload **ainda cru** e compara. Divergiu, rejeita.

**4. Conta o payload.** Cabeçote no primeiro byte, estado `Q_ITER(n)`. Cada byte
vira `MK_PAY` e o contador desce. Em `Q_ITER_0`, o próximo símbolo tem de ser
`MK_CRC`.

### A ordem importa, e o compilador não avisa

`MK_PAY` **sobrescreve** o valor do byte. Se a contagem rodasse antes da fase 3,
o CRC seria calculado sobre dados destruídos — sem erro de compilação, sem aviso,
e o programa ainda aceitaria e rejeitaria frames. A fase 3 tem de vir primeiro.

### O contador mora no estado

Os 256 estados `Q_ITER_n` guardam o valor de `LEN`; decrementar é uma transição.
A alternativa, escrever o comprimento em unário na fita, exige voltar à região de
trabalho a cada byte: `O(n²)` passos. Aqui é `O(n)`.

---

## 4. Modelo formal

```text
M = (Q, Σ, Γ, δ, q0, q_aceita, q_rejeita)
```

- `Σ` = bytes `0x00..0xFF`
- `Γ` = `Σ` ∪ `{S_BRANCO, MK_SOH, MK_LEN, MK_PAY, MK_CRC, MK_EOT}`
- `δ` é **parcial**: par sem regra → a máquina para e rejeita
- 261 estados de controle; 515 transições na tabela

Marcadores ficam acima de `0xFF`, em células `uint16_t`:

| Símbolo | Valor | Uso |
|---|---|---|
| `S_BRANCO` | 0x100 | célula vazia |
| `MK_SOH` | 0x101 | SOH validado (registro de auditoria) |
| `MK_LEN` | 0x102 | reservado, não usado pela máquina atual |
| `MK_PAY` | 0x103 | byte de payload já contado |
| `MK_CRC` | 0x104 | campo de CRC recebido |
| `MK_EOT` | 0x105 | EOT processado |

A separação é obrigatória, não cosmética: com marcadores `'#'` ou `'x'`, um
payload contendo esses bytes seria indistinguível de uma marcação.

### Estados

| Estado | Valor | Papel |
|---|---|---|
| `Q0` | 0 | exige `SOH` na primeira célula |
| `Q_SKIP` | 1 | avança até o branco após o `EOT` |
| `Q_PREP` | 2 | hook: marca, lê `LEN`, confere o CRC |
| `Q_ITER_n` | 10..265 | `n` bytes de payload faltando |
| `Q_ACEITA` | 400 | aceitação |
| `Q_REJEITA` | 401 | rejeição |

### Transições

| # | Origem | Lê | Escreve | Move | Destino |
|---|---|---|---|---|---|
| 1 | `Q0` | `SOH` | `MK_SOH` | → | `Q_SKIP` |
| 2 | `Q_SKIP` | `S_BRANCO` | — | ← | `Q_PREP` |
| 3 | `Q_SKIP` | ≠ branco | — | → | `Q_SKIP` |
| 4 | `Q_PREP` | `EOT` | `MK_EOT`, `MK_CRC` | → célula 2 | `Q_ITER(LEN)` |
| 5 | `Q_ITER_n` (n>0) | `MK_CRC` | — | 0 | `Q_REJEITA` |
| 6 | `Q_ITER_n` (n>0) | byte ≠ `MK_CRC` | `MK_PAY` | → | `Q_ITER_(n−1)` |
| 7 | `Q_ITER_0` | `MK_CRC` | — | 0 | `Q_ACEITA` |
| 8 | `Q_ITER_0` | byte ≠ `MK_CRC` | — | 0 | `Q_REJEITA` |

`Q_PREP` rejeita também se o CRC divergir ou se o frame for internamente
inconsistente. A máquina é **determinística**: para cada par `(estado, símbolo)`
existe no máximo uma regra aplicável. As linhas 5 e 8 são as duas metades da
contagem — sobra e falta. Testar só uma seria meio teste.

---

## 5. Arquitetura

Motor genérico (`mt.c`) e máquina como dado (`maquina_uart.c`). O motor não
conhece o protocolo; recebe fita, tabela e um hook.

```text
main.c                      orquestra: monta frame, instala hook, relata
  ├── maquina_uart.c        a tupla da UART
  ├── crc8.c                primitiva de integridade
  └── mt.c / mt.h           motor: fita, cabeçote, δ
        └── protocolo.h     constantes e alfabeto de fita
```

A tabela é gerada em laço, não escrita à mão: os 256 estados do contador e suas
512 transições saem de cinco linhas de código.

---

## 6. Decisões de projeto

**Sem alocação dinâmica.** Tudo estático ou em pilha. Memória conhecida em tempo
de compilação e tempo previsível — requisito de embarcado.

**Fita finita de 768 células.** A MT teórica é infinita; esta não é. Consequência
declarada: a implementação é um **autômato linearmente limitado**, o que é a
condição de qualquer implementação física. O guarda é `len + 8 > TAPE_SIZE`, logo
o frame máximo é **760 bytes**. Acima disso o programa devolve `MT_LIMITE`, não
corrompe memória.

**Três resultados, não dois.** `MT_ACEITA`, `MT_REJEITA` e `MT_LIMITE`. "Não
terminou no limite" não é "rejeitou", e a saída preserva a diferença.

**Hook declarado para a fase de CRC.** A acumulação usa `crc8_passo` em vez de
65.536 transições explícitas (256 × 256, cerca de 800 KB de tabela — inviável em
microcontrolador). A fita continua sendo o rascunho: cada byte custa uma leitura.

**Fita como rascunho auditável.** Ao fim da aceitação, a fita mostra o frame
inteiro marcado — `[S] LEN [P] [P] [P] [C] [E]` — o que permite inspecionar o
caminho percorrido, não apenas o veredito.

---

## 7. Testes

Sete casos, embutidos em `main.c`:

| # | Frame | Esperado | Motivo |
|---|---|---|---|
| 1 | `01 03 41 42 43 52 04` | aceita | tudo coincide |
| 2 | `01 03 41 42 43 00 04` | rejeita | CRC divergente |
| 3 | `01 05 41 42 43 52 04` | rejeita | `LEN` maior que o payload |
| 4 | `01 02 41 42 43 52 04` | rejeita | `LEN` menor que o payload |
| 5 | `02 03 41 42 43 52 04` | rejeita | primeiro byte não é `SOH` |
| 6 | `01 00 00 04` | aceita | payload vazio |
| 7 | `01 01 5A 81 04` | aceita | payload de 1 byte |

O caso 6 é o de fronteira: o laço de contagem não executa e o CRC de zero bytes
tem de ser `0x00`. Implementações ingênuas quebram aqui.

Um invariante útil para depurar: em toda execução existe **exatamente um**
movimento à esquerda — o retorno do branco ao `EOT` na fase 2.

---

## 8. Compilar e executar

```bash
make run        # compila e executa a suíte
make clean      # limpa artefatos
```

Sem `Makefile`:

```bash
gcc -std=c99 -Wall -Wextra -O2 -o uart_mt src/mt.c src/maquina_uart.c src/crc8.c src/main.c
./uart_mt
```

Compilação correta é compilação **silenciosa**.

```text
CASO                         ESPERA   OBTEVE   RESULTADO
--------------------------------------------------------
valido LEN=3 ABC             aceita   aceita   OK
CRC incorreto                rejeita  rejeita  OK
LEN=5, payload 3             rejeita  rejeita  OK
LEN=2, payload 3             rejeita  rejeita  OK
sem SOH                      rejeita  rejeita  OK
payload vazio LEN=0          aceita   aceita   OK
payload de 1 byte            aceita   aceita   OK
--------------------------------------------------------
todos os casos passaram
```

Saída `0` quando todos passam.

---

## 9. Limitações

- **A linguagem é regular**, por ser finita. A Máquina de Turing é escolha de
  projeto, não exigência formal — ver seção 2.
- Fita finita: frames acima de 760 bytes retornam `MT_LIMITE`.
- A fase de CRC é um **macro-passo**, não transições elementares uma a uma.
- `MK_LEN` está reservado e não é usado pela máquina atual.
- A suíte é embutida em `main.c`; não há leitura de arquivo externo de casos.
- Sem verificação de paridade ou enquadramento de bit — pertencem à camada do
  periférico UART.

---

## Referências

- SIPSER, M. *Introduction to the Theory of Computation*. 3. ed. Cengage, 2012.
- HOPCROFT, J.; MOTWANI, R.; ULLMAN, J. *Introdução à Teoria de Autômatos,
  Linguagens e Computação*. 2. ed. Campus, 2003.
- TURING, A. M. *On Computable Numbers, with an Application to the
  Entscheidungsproblem*. Proc. London Math. Soc., v. 42, 1936.
- CHOMSKY, N. *Three Models for the Description of Language*. IRE Trans.
  Information Theory, v. 2, n. 3, 1956.