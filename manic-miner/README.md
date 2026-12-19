# Manic Miner MC-1000

> ## ⚠ REQUER ROM B + PL48 (48 KB)
>
> **Não roda no MC-1000 de fábrica (16 KB) nem só com a ROM A.**
> Os binários têm ~29,5 KB (as 20 cavernas moram na RAM da PL48,
> `$4000–$BFFF`, abaixo da janela de VRAM em `$8000`) e a pilha
> fica no topo da PL48 (`$BFF0`). Sem a expansão, o carregamento
> não cabe e o jogo não deve ser tentado. A tela de título traz
> o mesmo aviso: "REQUER ROM B + PL48 48KB".

Conversão homebrew do clássico **Manic Miner** (ZX Spectrum
48 KB, 1983) para o **CCE MC-1000 com ROM B + PL48**, recriada
do zero em C (z88dk, alvo `+mc1000`). Implementação original:
nenhum código, mapa, desenho ou som do original foi copiado, e
nenhuma ROM foi usada ou baixada — regras recriadas a partir de
descrições públicas, layouts das cavernas desenhados para esta
conversão a partir dos nomes/temas públicos, sprites e sons
próprios para o hardware do MC-1000.

**Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.**

Conjunto **Spectrum 48k - MC 1000** (clássicos de 48 KB exigindo
ROM B + PL48). Entrega local, sem publicação. Motor no padrão do
Jetpac MC-1000: modo de jogo inicializado (página de variáveis
`0x0100–0x01FF` reinicializada, placar espelhado em
MC_SCOREA/B, IRQ da ROM não encadeada), leitura direta da matriz
do teclado pelo AY-3-8910 (direção do reg7 reescrita a cada
varredura), IRQ própria de 368 Hz só contando ticks, desenho
incremental (apaga redesenhando os ladrilhos sob os sprites;
sprite parado não é redesenhado) e fita gaming `TLOAD` + reserva
BASIC `LOAD`+`RUN` de cada versão de vídeo.

## Duas versões de vídeo (mesma fonte)

- **RG6/HGR — versão fiel** (`manic-rg6.wav`): 256×192, 2 cores
  (branco sobre preto), porta `0x80 = 0x9E`, VRAM em `0x8000`,
  1 bit/pixel. Resolução horizontal do Spectrum, caverna em
  linhas sobre fundo escuro. Custo declarado: só 2 cores.
- **CG6 — versão colorida** (`manic-cg6.wav`): 128×192, 4 cores,
  porta `0x80 = 0x98` (CSS=0: verde/amarelo/azul/vermelho),
  2 bits/pixel. Aqui a cor acrescenta: fundo azul, Willy amarelo
  de chapéu vermelho e macacão verde, plataformas e guardiões
  alternando verde/vermelho/amarelo por caverna, itens piscando
  amarelo/vermelho, espinhos e pisos desmoronáveis vermelhos e
  barra de ar verde que fica vermelha no fim. Custo declarado:
  metade da resolução horizontal (coordenadas lógicas de 256 px
  nas duas versões; o CG6 desenha com metade da largura).

De cada versão há a fita principal do **modo de jogo**
(`-subtype=gaming`, carregamento por `TLOAD`) e a reserva
**BASIC** (`-basic`, `LOAD` + `RUN`), em `.wav` (MAME) e `.cas`
(outros emuladores).

## O jogo

- **20 cavernas com os nomes clássicos**, na ordem: Central
  Cavern, The Cold Room, The Menagerie, Abandoned Uranium
  Workings, Eugene's Lair, Processing Plant, The Vat, Miner
  Willy meets the Kong Beast (na tela: "Willy Meets the Kong
  Beast"), Wacky Amoebatrons, The Endorian Forest, Attack of
  the Mutant Telephones (na tela: "Attack of Mutant
  Telephones"), Return of the Alien Kong Beast (na tela:
  "Return of the Kong Beast"), Ore Refinery, Skylab Landing
  Bay, The Bank, The Sixteenth Cavern, The Warehouse,
  Amoebatrons' Revenge, Solar Power Generator e The Final
  Barrier. Os layouts são originais desta conversão (5
  arquétipos com espelhamento, variações e recursos por
  caverna), não os mapas do original; um gerador
  (`tools/gen_caverns.py`) verifica que itens e saída são
  alcançáveis em todas.
- Em cada caverna, recolha os **5 itens** piscando (chave, gema,
  moeda ou frasco conforme a caverna) para **abrir a porta de
  saída** e entre nela antes de o **ar** acabar (barra no rodapé,
  com o nome da caverna; o ar diminui nas cavernas avançadas e
  apita aos 30/20/10).
- **Guardões em patrulha** (2 a 4 por caverna, mais rápidos nas
  avançadas; tipos temáticos próprios: amoeba, telefone mutante,
  pinguim, robô, canguru, morcego; guardião vertical nas
  cavernas 5, 14 e 19) matam no contato. **Espinhos** matam.
  **Queda alta** (mais de ~44 px) mata. **Pisos desmoronáveis**
  (vermelhos, da caverna 2 em diante) somem sob os pés em dois
  estágios. **Esteiras** (da caverna 3) empurram Willy.
  **Plataformas móveis** horizontais e verticais (cavernas 4, 7,
  8, 12, 14, 16 e 20) carregam Willy.
- **Pontos:** item 100, bônus do ar restante ao sair (2 por
  unidade). **3 vidas**, vida extra a cada 10.000 pontos,
  recorde enquanto o programa estiver ligado, placar com teto
  de 30.000 (inteiro de 16 bits). Ao morrer, Willy renasce no
  início da caverna com ar cheio, itens já recolhidos mantidos,
  pisos desmoronados restaurados e invulnerabilidade breve
  piscando. Completar a caverna 20 vence o jogo.
- Pulo com **trajetória comprometida**, como no clássico: a
  direção é escolhida na decolagem e não se corrige no ar.
- Som AY original: pulo, item, saída, morte, vida extra e aviso
  de ar. Sem música contínua (corte declarado abaixo).

## Controles

Quem começa o jogo escolhe o modo, e não se mistura no meio da
partida:

| Ação | Teclado (começar por `M`) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Esquerda/direita | `O` / `P` | direções |
| Pular | `M` (ou espaço) | fogo ou cima |
| Título/fim: começar/voltar | `M` | botão de fogo |

Se o joystick de tela do MAME4droid não responder mesmo começando
pelo fogo, confira nas configurações da máquina/DIP switches do
MAME a opção **"JOYSTICK A (P1) keyboard mapping" = On**: sem ela
o joystick 1 não entra na matriz e nenhum código do jogo consegue
ligá-la de dentro. O teclado virtual funciona independentemente.

## Como carregar

Pré-requisito: **MC-1000 com ROM B + PL48 (48 KB)** — no
emulador, a configuração equivalente de 48 KB com a ROM B; no
hardware, a placa PL48 conectada.

Arquivo principal: **`manic-rg6.wav`** (fiel) ou
**`manic-cg6.wav`** (colorida).

1. Copie o `.wav` para a pasta **`MAME4droid/roms`** do celular
   (nome exato, sem sufixo `(1)`).
2. Abra o MAME4droid e inicie o **MC-1000 vazio**
   (`[Inicia vazio]`), até o prompt `OK` do BASIC.
3. Menu do MAME (**START+COIN** juntos) → **File Manager →
   Cassette** → selecione o `.wav`.
4. **Tape Control → Rewind**.
5. No BASIC, digite **`TLOAD`** e aperte Enter.
6. Menu do MAME → **Tape Control → Play** e aguarde carregar
   (~29,5 KB de fita rápida).
7. Na tela de título, comece com **`M`** (teclado) ou com o
   **fogo do joystick** (joystick).

### Se não carregar

- **Versão alternativa (BASIC):** `manic-rg6-basic.wav` ou
  `manic-cg6-basic.wav`, monte do mesmo jeito, rebobine, digite
  **`LOAD`**, dê Play e, no prompt `OK`, digite **`RUN`**.
- Confira rebobinar antes de tentar de novo e dar Play depois do
  `TLOAD`/`LOAD`.

As fitas foram geradas com `-Cz--fast` (timing rápido, para
emulador); para hardware real, recompilar sem esse flag.

## Limites e cortes declarados

- **Layouts originais**, não os mapas do Spectrum: os nomes e
  temas são os clássicos, mas cada caverna é um desenho novo
  (arquétipos reutilizados com espelhamento/variações), sem os
  truques específicos do original (interruptores do Kong Beast,
  Eugene que desce ao pegar o último item, feixe do gerador
  solar, Skylabs que caem) — os guardiões verticais e as
  plataformas móveis fazem o papel temático.
- **Plataformas atravessáveis por baixo** (adaptação): Willy pula
  através delas e pousa no topo; só as paredes são sólidas de
  lado. Isso torna as subidas mais tolerantes que no original.
- Sem música contínua nem tela de nome/recorde; um jogador só.
  Nomes longos de 3 cavernas abreviados na tela (acima).
- A troca de caverna leva ~1 s desenhando a caverna nova
  (desenho em C do sccz80); durante a partida o desenho é
  incremental. O ritmo medido no emulador genérico é de ~15–19
  passos de física por segundo (compensado por dt), mais lento
  que o original; o ar acompanha os passos, então o tempo real
  por caverna é maior que o nominal.
- Itens recolhidos **ficam recolhidos** ao morrer (o ar e os
  pisos desmoronados são restaurados).

## Testes — o que o smoke prova e o que não prova

`tests/smoke_z80.py` roda o binário gaming de cada versão num
emulador Z80 genérico **configurado para 48 KB** (sem BIOS):
simula o AY-3-8910 com a direção do reg7 imposta (começando
errada de propósito), a porta `0x80` e a IRQ de 368 Hz, e lê
variáveis do `.map`. **RG6: 36/36 verificações OK. CG6: 36/36
verificações OK** — binário >16 KB cabendo abaixo da VRAM, modo
de vídeo, página do modo de jogo, vetor IM1 próprio, pilha no
topo da PL48, título, partida nos dois modos de entrada (andar
O/P e joystick, pular e pousar), item recolhido pontuando, piso
desmoronando (caverna 2), esteira empurrando (3), plataforma
móvel carregando (4), **as 20 cavernas carregando e completando
pela saída até a vitória**, morte por guardião/queda alta/ar,
renascimento, fim de jogo e volta ao título.
`preview-rg6.png` / `preview-cg6.png` e os `preview-title-*.png`
saem do framebuffer desse teste. O gerador de cavernas também
verifica alcance de itens/saída nas 20 (BFS andar/cair/pular).

**O que ele não prova:** carga da fita, leitura real do
teclado/joystick, ritmo, cores e som no aparelho, nem o
comportamento com a ROM B/PL48 reais — aguardando o teste do
Marcelo no MAME4droid configurado para 48 KB/ROM B (inclusive
confirmar o RG6 na tela dele). Se algo sair deslocado ou em modo
errado, uma foto da tela resolve o diagnóstico.

## Arquivos

- `src/manic.c` — fonte única das duas versões (1.697 linhas;
  `-DVIDEO_RG6=1` fiel, `-DVIDEO_RG6=0` colorida).
- `src/caverns.h` — 20 cavernas geradas (mapas 32×16, nomes,
  metadados), gerado por `tools/gen_caverns.py` (não editar à
  mão; regenerar com `python3 tools/gen_caverns.py`).
- `manic-rg6.bin` / `.cas` / `.wav` — RG6 principal
  (modo de jogo/TLOAD, 29.528 bytes; BSS até 0x7458).
- `manic-rg6-basic.bin` / `.cas` / `.wav` — RG6 reserva
  `LOAD` + `RUN` (29.281 bytes; BSS até 0x7636).
- `manic-cg6.bin` / `.cas` / `.wav` — CG6 principal
  (modo de jogo/TLOAD, 29.683 bytes; BSS até 0x74F3).
- `manic-cg6-basic.bin` / `.cas` / `.wav` — CG6 reserva
  `LOAD` + `RUN` (29.436 bytes; BSS até 0x76D1).
- `*.map` — símbolos de cada build (o smoke lê as variáveis).
- `build.sh` — recompila as quatro fitas com o z88dk local do
  projeto do Freeway.
- `tests/smoke_z80.py` — smoke test parametrizado:
  `python3 tests/smoke_z80.py manic-rg6 rg6` ou
  `python3 tests/smoke_z80.py manic-cg6 cg6` (regenera as
  prévias da versão).
- `preview-rg6.png`, `preview-cg6.png`, `preview-title-rg6.png`,
  `preview-title-cg6.png` — prévias do framebuffer do smoke.
