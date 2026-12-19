# Sabre Wulf MC-1000

> ## ⚠ REQUER ROM B + PL48 (48 KB DE RAM)
>
> **Este jogo NÃO roda no MC-1000 de fábrica de 16 KB.** Ele é do
> conjunto **Spectrum 48k - MC 1000** (clássicos de 48 KB do ZX
> Spectrum) e exige a expansão **PL48 conectada, com a ROM B**
> (MC-1000B incorporada): os binários têm ~26,5 KB, ocupam a RAM
> da expansão (`$4000–$BFFF`, terminando abaixo da janela de VRAM
> em `$8000`) e guardam na memória a selva inteira de 256 telas.
> Sem a PL48, não carregue a fita. O aviso também está na tela de
> título do jogo.

Conversão homebrew do clássico **Sabre Wulf** (Ultimate, ZX
Spectrum 48K, 1984) para o **CCE MC-1000 com PL48**, recriada do
zero em C (z88dk, alvo `+mc1000`). Implementação original: nenhum
código, desenho, mapa ou som do original foi copiado, e nenhuma
ROM foi usada ou baixada — regras recriadas a partir de descrições
públicas, labirinto gerado na partida, sprites e sons próprios
para o hardware do MC-1000.

**Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.**

Entrega local, sem publicação. Reaproveita o motor do Jetpac
MC-1000: modo de jogo inicializado (página de variáveis
0x0100–0x01FF reinicializada, placar espelhado em MC_SCOREA/B,
IRQ da ROM não encadeada), IRQ própria de 368 Hz só contando
ticks, leitura direta da matriz do teclado pelo AY-3-8910 (reg7
reescrito a cada varredura), desenho incremental sem piscada e
temporização compensada por dt.

## Duas versões de vídeo (mesma fonte)

- **CG6 — versão principal, colorida** (`sabre-wulf-cg6.wav`):
  128×192, 4 cores, porta `0x80 = 0x98` (CSS=0:
  verde/amarelo/azul/vermelho), 2 bits/pixel. A cor é a alma do
  jogo: chão verde, copas azuis ou vermelhas conforme o bioma da
  tela, explorador amarelo de chapéu vermelho, bichos e flores
  coloridos por tipo/efeito. Custo declarado: metade da
  resolução horizontal.
- **RG6/HGR — versão fiel** (`sabre-wulf-rg6.wav`): 256×192,
  2 cores (branco/preto), porta `0x80 = 0x9E`, VRAM em `0x8000`,
  1 bit/pixel. Resolução horizontal do Spectrum; flores e bichos
  se distinguem pela forma (a legenda da tela de título ensina).
  Custo declarado: só 2 cores.

De cada versão há a fita principal do **modo de jogo**
(`-subtype=gaming`, carregamento por `TLOAD`) e a reserva
**BASIC** (`-basic`, `LOAD` + `RUN`), em `.wav` (MAME) e `.cas`
(outros emuladores) — sempre com a PL48 conectada.

## O jogo

- **Selva de 16×16 = 256 telas interligadas**, gerada a cada
  partida como labirinto (árvore geradora + atalhos): todas as
  telas são alcançáveis por construção, e a posição dos pedaços
  e da caverna muda a cada selva. Cada tela tem mata nas bordas
  com aberturas nas passagens, árvores/pedras de obstáculo
  (corredores das aberturas sempre livres), textura de chão e
  bioma próprios, vindos de uma tabela de atributos das 256
  telas — um dos usos da RAM extra da PL48, junto com o mapa de
  telas visitadas (o HUD mostra o **% explorado**).
- **Objetivo:** recolher os **4 pedaços do amuleto** (um no fundo
  de cada quadrante da selva) e entrar na **caverna do guardião**
  (tela mais distante do início). Sem o amuleto completo o
  guardião barra a entrada; com ele, você sai da selva, ganha
  bônus e uma **selva nova** começa, com bichos mais rápidos.
- **Espada:** golpe no rumo para onde o explorador olha. Mata
  cobra, aranha, nativo, morcego e escorpião — mas **não o
  hipopótamo** (invulnerável, investe quando alinhado) nem o
  guardião: deles, desvie.
- **Bichos** (2 a 5 por tela, repovoando com o tempo): cobra e
  escorpião vagueiam, aranha e nativo perseguem, morcego vagueia
  rápido, hipopótamo patrulha e investe. Contato mata (exceto
  sob imunidade ou no renascimento piscando).
- **Flores de efeito** (em ~1/5 das telas, legenda na segunda
  página do título): **cruz vermelha paralisa**, **losango azul
  inverte os controles**, **estrela amarela acelera** e **anel
  imuniza** — efeito temporário, com letra e barra no HUD.
- **Pontos:** tela nova 10, flor 50, bicho 100, pedaço do
  amuleto 500, sair da selva 1.000 + 100 por vida. **4 vidas**,
  vida extra a cada 5.000 pontos, renascimento na entrada da
  tela atual. Recorde guardado enquanto o programa estiver
  ligado.
- Som AY original: golpe de espada, morte de bicho, pegar
  pedaço/flor, morte, vida extra e vitória.

## Controles

Quem começa o jogo escolhe o modo, porque a tecla **Q é
eletricamente o mesmo ponto do "baixo" do joystick 1** (linha Y1
da matriz: A, cima=I, baixo=Q, esquerda=Y, direita=1, fogo=9).

| Ação | Teclado (começar por `M`) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Andar | `O`/`P` lados, `Q` sobe, `A` desce | direções |
| Espada | `M` (ou espaço) | botão de fogo |
| Título/fim: começar/voltar | `M` | botão de fogo |

Não misture os modos no meio da partida: no modo teclado, `Q`
sobe e `A` desce; no modo joystick, o mesmo ponto elétrico de
`Q` é o "baixo" do manche.

Se o joystick de tela do MAME4droid não responder mesmo começando
pelo fogo, confira nas configurações da máquina/DIP switches do
MAME a opção **"JOYSTICK A (P1) keyboard mapping" = On**: sem ela
o joystick 1 não entra na matriz e nenhum código do jogo consegue
ligá-la de dentro. O teclado virtual funciona independentemente.

## Como carregar (com a PL48 conectada)

Arquivo principal: **`sabre-wulf-cg6.wav`** (colorida) ou
**`sabre-wulf-rg6.wav`** (fiel). No EMU1000, ligue a PL48 (ROM B)
antes; no hardware, a placa precisa estar conectada.

1. Copie o `.wav` para a pasta das fitas (no MAME4droid,
   `MAME4droid/roms`, nome exato, sem sufixo `(1)`).
2. Inicie o MC-1000 **com a PL48/ROM B** até o prompt do BASIC.
3. Monte o `.wav` no cassete e rebobine (no MAME4droid: menu
   **START+COIN** → **File Manager → Cassette** → arquivo;
   **Tape Control → Rewind**).
4. No BASIC, digite **`TLOAD`** e aperte Enter.
5. Dê **Play** na fita e aguarde carregar (~26,5 KB).
6. Na tela de título, comece com **`M`** (teclado) ou com o
   **fogo do joystick** (joystick).

### Se não carregar

- **Versão alternativa (BASIC):** `sabre-wulf-cg6-basic.wav` ou
  `sabre-wulf-rg6-basic.wav`, monte do mesmo jeito, rebobine,
  digite **`LOAD`**, dê Play e, no prompt `OK`, digite **`RUN`**.
- Confira rebobinar antes de tentar de novo, dar Play depois do
  `TLOAD`/`LOAD` — e que a **PL48 está conectada**: sem ela o
  programa não cabe na RAM.

As fitas foram geradas com `-Cz--fast` (timing rápido, para
emulador); para hardware real, recompilar sem esse flag.

## Limites declarados

- **Exige ROM B + PL48 (48 KB)**; não há versão de 16 KB deste
  título — é a premissa do conjunto Spectrum 48k - MC 1000.
- A selva é **gerada**, não é o mapa do original: 256 telas
  interligadas com pedaços e caverna posicionados por distância,
  mas o desenho de cada tela (obstáculos, bioma, bichos, flores)
  é procedural, com corredores livres nas passagens — não há
  telas "de desenho fixo" como no clássico.
- Trocar de tela e desenhar o título levam uma fração de segundo
  (desenho em C do sccz80); durante a partida o desenho é
  incremental. O RG6 é um pouco mais lento que o CG6.
- Se a tela da caverna tiver passagem para o norte, ela fica
  atrás do guardião: sem o amuleto completo, saia por outra
  passagem; com ele, entrar na caverna vence a selva.
- Um jogador só; sem tela de nome/recorde. Placar com teto de
  30.000 pontos (inteiro de 16 bits). A flor de paralisia impede
  andar, mas a espada continua funcionando.

## Testes — o que o smoke prova e o que não prova

`tests/smoke_z80.py` roda o binário gaming de cada versão num
emulador Z80 genérico **configurado para 48 KB/PL48** (RAM
$0000–$BFFF, VRAM em $8000, pilha abaixo da janela de vídeo, sem
BIOS): simula o AY-3-8910 com a direção do reg7 imposta
(começando errada de propósito), a porta `0x80` e a IRQ de
368 Hz, e lê variáveis do `.map`.
**CG6: 34/34 verificações OK. RG6: 34/34 verificações OK** —
binário >16 KB e abaixo da VRAM, modo de vídeo, página do modo
de jogo, vetor IM1 próprio, título, partida nos dois modos de
entrada (andar O/P/Q/A e direções do joystick, espada nos dois),
labirinto de 256 telas todo alcançável, passagem para a tela
vizinha, flor aplicando efeito, pedaço do amuleto recolhido,
caverna vencendo a selva com o amuleto completo e selva seguinte
(nível 2), morte por contato, renascimento, fim de jogo e volta
ao título. `preview-cg6.png` / `preview-rg6.png` e os
`preview-title-*.png` saem do framebuffer desse teste.

**O que ele não prova:** carga da fita na ROM B, comportamento
com a PL48 real/EMU1000, leitura real do teclado/joystick, ritmo
e som no aparelho — aguardando o teste do Marcelo com a PL48
(EMU1000 ou hardware). Se algo sair deslocado ou em modo errado,
uma foto da tela resolve o diagnóstico.

## Arquivos

- `src/sabre_wulf.c` — fonte única das duas versões (2.334
  linhas; `-DVIDEO_RG6=0` colorida principal, `-DVIDEO_RG6=1`
  fiel).
- `sabre-wulf-cg6.bin` / `.cas` / `.wav` — CG6 principal
  (modo de jogo/TLOAD, 26.776 bytes; BSS até 0x6998).
- `sabre-wulf-cg6-basic.bin` / `.cas` / `.wav` — CG6 reserva
  `LOAD` + `RUN` (26.529 bytes; BSS até 0x6B76).
- `sabre-wulf-rg6.bin` / `.cas` / `.wav` — RG6 principal
  (modo de jogo/TLOAD, 26.621 bytes; BSS até 0x68FD).
- `sabre-wulf-rg6-basic.bin` / `.cas` / `.wav` — RG6 reserva
  `LOAD` + `RUN` (26.374 bytes; BSS até 0x6ADB).
- `*.map` — símbolos de cada build (o smoke lê as variáveis).
- `build.sh` — recompila as quatro fitas com o z88dk local do
  projeto do Freeway.
- `tests/smoke_z80.py` — smoke test parametrizado:
  `python3 tests/smoke_z80.py sabre-wulf-cg6 cg6` ou
  `python3 tests/smoke_z80.py sabre-wulf-rg6 rg6` (regenera as
  prévias da versão).
- `preview-cg6.png`, `preview-rg6.png`, `preview-title-cg6.png`,
  `preview-title-rg6.png` — prévias do framebuffer do smoke.
