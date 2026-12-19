# Knight Lore MC-1000

Conversão homebrew do clássico **Knight Lore** (Ultimate, ZX
Spectrum 48 KB, 1984) para o **CCE MC-1000**, recriada do zero em
C (z88dk, alvo `+mc1000`). Implementação original: nenhum código,
desenho, som ou dado do original foi copiado, e nenhuma ROM foi
usada — regras recriadas a partir de descrições públicas, com
salas, sprites e sons próprios para o hardware do MC-1000
(`tools/gen_data.py` gera a arte e as salas por primitivas).

**Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.**

Conjunto **Spectrum 48k - MC 1000** (pedido de Marcelo em
2026-12-18). Entrega local, sem publicação.

## ⚠️ Requisito: ROM B + PL48 (48 KB) — obrigatório

**Este jogo exige a expansão PL48 conectada, com a ROM B
(MC-1000B) e os 48 KB de RAM. Não roda no MC-1000 de fábrica de
16 KB nem só com a ROM A.** O binário tem 29.660 bytes (BSS até
`$74DC` na fita principal; `$76BA` na reserva BASIC) e o buffer
da sala estática mora em `$A000`, na RAM da PL48, com a pilha no
topo dos 48 KB (`$BFFF`, detectada pelo CRT). A tela de título
também declara o requisito.

## Vídeo: RG6/HGR fiel (sem versão CG6)

Uma só versão de vídeo: **RG6/HGR 256×192, branco sobre preto**
(porta `0x80 = 0x9E`, VRAM em `0x8000`, 1 bit/pixel). O original
é monocromático por sala, então o RG6 é a versão fiel e a
resolução horizontal do Spectrum preserva o desenho isométrico;
uma CG6 colorida custaria metade da resolução e não acrescentaria
legibilidade ao Filmation — ficou fora, por decisão declarada.
De cada fita há a principal do **modo de jogo** (`-subtype=gaming`,
carregamento por `TLOAD`) e a reserva **BASIC** (`-basic`,
`LOAD` + `RUN`), em `.wav` e `.cas`.

Motor no padrão do conjunto: modo de jogo inicializado (página
`0x0100–0x01FF` reinicializada, placar espelhado em
`MC_SCOREA/B`, IRQ da ROM não encadeada), IRQ própria de 368 Hz
só contando ticks, matriz do teclado lida direto pelo AY-3-8910
reescrevendo o reg7 a cada varredura, e desenho incremental sem
piscada — a sala estática fica num buffer em `$A000` (RAM da
PL48) e cada frame só restaura as caixas dos sprites e os
redesenha por cima, com blitter e restauração em assembly.

## O jogo

- **Castelo isométrico estilo Filmation com 48 salas** (grade
  8×6, dezenas como pedido), cada uma 8×8 tiles com paredes de
  tijolo, portas nos quatro lados (onde há vizinha), decoração
  (janela, bandeira, tocha ou vitral), xadrez de piso em duas
  paridades ou piso liso, e 16 padrões de blocos: degraus,
  blocos, pilhas, torres e **blocos empurráveis** (com runa em
  X) que também servem de apoio para subir. Salas visitadas
  aparecem no minimapa do HUD e valem 10 pontos na primeira vez.
- **A missão:** levar **14 objetos** (cálice, gema, poção, chave,
  coroa, orbe, anel, espada, escudo, livro, vela, moeda, flor e
  cristal), um de cada vez, ao **caldeirão do mago** na sala
  central do castelo, antes que acabem os **40 dias**. Cada
  entrega vale 250 pontos; vencer rende 100 por dia restante.
  Pegar, trocar (encostar em outro objeto larga o atual) e
  entregar é automático ao encostar — sem botão de pegar.
- **Ciclo dia/noite** de 90 segundos (45 de dia, 45 de noite),
  com arco do sol/lua no HUD. Ao anoitecer, Sabreman se
  transforma em **lobo** (mais rápido, pula mais alto, música
  muda); ao amanhecer volta a ser homem e perde um dia. Durante
  a transformação ele fica parado e invulnerável por instantes.
- **Inimigos** por sala conforme a distância do início (0 a 2):
  fantasma que persegue devagar, morcego rápido, aranha de chão
  e caveira flutuante. Contato mata: **5 vidas**, renascimento
  na porta por onde entrou, com invulnerabilidade breve.
- Pulo com gravidade, subida em degraus e blocos, queda das
  bordas, sombra no chão e profundidade do pintor (quem está
  atrás do caldeirão é desenhado antes dele).
- Som AY original: música de dia e de noite no canal B e efeitos
  de pulo, pegar, entregar, empurrar (ruído), porta, morte,
  transformação (uivo/sino) e vitória.

## Controles

Movimento isométrico nas quatro diagonais da tela. Quem começa
o jogo escolhe o modo, porque a tecla **Q é eletricamente o
mesmo ponto do "baixo" do joystick 1** (linha Y1 da matriz:
cima=I, baixo=Q, esquerda=Y, direita=1, fogo=9).

| Ação | Teclado (começar por `M`) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Noroeste / sudeste | `O` / `P` | esquerda / direita |
| Nordeste / sudoeste | `Q` / `A` | cima / baixo |
| Pular | `M` (ou espaço) | botão de fogo |
| Título/fim: começar/voltar | `M` | botão de fogo |

Combinações (ex.: `O`+`Q`) andam nas direções cardeais da tela.
Não misture os modos no meio da partida. Se o joystick de tela
do MAME4droid não responder mesmo começando pelo fogo, confira
nas configurações da máquina/DIP switches a opção
**"JOYSTICK A (P1) keyboard mapping" = On**; o teclado virtual
funciona independentemente.

## Como carregar (com a PL48 conectada)

Arquivo principal: **`knightlore-rg6.wav`**.

1. Conecte a **PL48** (ROM B, 48 KB) e copie o `.wav` para a
   pasta de fitas do emulador/hardware (nome exato, sem sufixo
   `(1)`).
2. Ligue a máquina até o prompt `OK` do BASIC da ROM B
   (banner de 48 KB).
3. Monte a fita e rebobine.
4. No BASIC, digite **`TLOAD`** e aperte Enter.
5. Dê **Play** na fita e aguarde carregar (~29,7 KB).
6. Na tela de título, comece com **`M`** (teclado) ou com o
   **fogo do joystick** (joystick).

### Se não carregar

- **Versão alternativa (BASIC):** `knightlore-rg6-basic.wav`,
  monte do mesmo jeito, rebobine, digite **`LOAD`**, dê Play e,
  no prompt `OK`, digite **`RUN`**.
- Confira a PL48 conectada (sem ela o programa não cabe nem
  encontra o buffer em `$A000`), rebobinar antes de tentar de
  novo e dar Play depois do `TLOAD`/`LOAD`.

As fitas foram geradas com `-Cz--fast` (timing rápido, para
emulador); para hardware real, recompilar sem esse flag.

## Limites e cortes declarados

- **48 salas** contra as 128 do original; o castelo é uma grade
  8×6 com todas as vizinhas ligadas por portas (sem salas
  secretas nem portas trancadas), 16 padrões de blocos
  reaproveitados com decoração/piso/inimigos variados.
- Os 14 objetos são aceitos **em qualquer ordem** (o mago não
  pede um específico por vez) e ficam em salas fixas, sem
  sorteio a cada partida.
- Pegar/trocar/entregar é automático ao encostar; não há botão
  de soltar no meio da sala (trocar por outro objeto larga o
  atual naquele ponto).
- Ao sair e voltar a uma sala, **blocos empurrados e inimigos
  reiniciam** na posição inicial da sala (objetos e entregas
  persistem). Sem dano de queda e sem combate: inimigo só mata
  no contato, como no espírito do original.
- A troca de sala leva ~0,7 s desenhando a sala nova (imagem-
  base pré-computada + portas, decoração e blocos por cima) e o
  jogo roda a ~24 passos/s no emulador Z80 do smoke (meta de
  30 com compensação por dt).
- Um jogador só; recorde guardado enquanto o programa estiver
  ligado; placar com teto de 30.000 pontos (inteiro de 16 bits).

## Testes — o que o smoke prova e o que não prova

`tests/smoke_z80.py` roda o binário gaming num emulador Z80
genérico configurado como PL48 (RAM `$0000–$BFFF`, pilha em
`$BFFF`, buffer em `$A000`), sem BIOS: simula o AY-3-8910 com a
direção do reg7 imposta (começando errada de propósito), a porta
`0x80` e a IRQ de 368 Hz, e lê variáveis do `.map`.
**42/42 verificações OK** — modo RG6, binário > 16 KB com BSS
além de `$4000` (prova do requisito PL48), página do modo de
jogo, vetor IM1 próprio, título, partida nos dois modos de
entrada (4 direções isométricas, pulo e pouso), empurrar bloco,
subir no bloco (pz=12), portas leste e norte trocando de sala,
inimigo matando e renascimento, pegar objeto, entregar no
caldeirão, virar lobo à noite e andar, amanhecer perdendo um
dia, 14º objeto vencendo, fim dos 40 dias e volta ao título.
`preview-title-rg6.png`, `preview-rg6.png` e
`preview-cauldron-rg6.png` saem do framebuffer desse teste
(melhor quadro de ~1 s, para não capturar no meio do desenho).

**O que ele não prova:** carga da fita na ROM B, leitura real do
teclado/joystick, ritmo e som no aparelho, e o comportamento na
PL48 real — aguardando o teste do Marcelo no hardware/emulador
com a placa. Se algo sair deslocado ou em modo errado, uma foto
da tela resolve o diagnóstico.

## Arquivos

- `src/knightlore.c` — fonte única (~2.200 linhas, RG6).
- `src/sprites.h`, `src/rooms.h`, `src/room_base.h` — gerados
  por `tools/gen_data.py` (arte, salas e imagem-base da sala;
  o `build.sh` regenera antes de compilar).
- `tools/gen_data.py` — gerador original de sprites, salas e
  imagem-base.
- `knightlore-rg6.bin` / `.cas` / `.wav` — principal
  (modo de jogo/TLOAD, 29.660 bytes; BSS até `$74DC`).
- `knightlore-rg6-basic.bin` / `.cas` / `.wav` — reserva
  `LOAD` + `RUN` (29.413 bytes; BSS até `$76BA`).
- `*.map` — símbolos de cada build (o smoke lê as variáveis).
- `build.sh` — regenera os dados e recompila as duas fitas com
  o z88dk local do projeto do Freeway.
- `tests/smoke_z80.py` — smoke test (requer os pacotes Python
  `z80` e `Pillow`): `python3 tests/smoke_z80.py knightlore-rg6`
  (regenera as três prévias).
- `preview-title-rg6.png`, `preview-rg6.png`,
  `preview-cauldron-rg6.png` — prévias do framebuffer do smoke.
