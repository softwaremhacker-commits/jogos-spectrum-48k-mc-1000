# Jet Set Willy MC-1000

Conversão homebrew do clássico **Jet Set Willy** (Software
Projects, ZX Spectrum 48 KB, 1984) para o **CCE MC-1000**,
recriada do zero em C (z88dk, alvo `+mc1000`). Implementação
original: nenhum código, desenho, som ou layout de sala do
original foi copiado, e nenhuma ROM foi usada — regras recriadas
a partir de descrições públicas, com salas, guardiões, itens e
sons próprios para o hardware do MC-1000.

**Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.**

Conjunto **Spectrum 48k - MC 1000**, entrega local, sem
publicação.

> ## ⚠️ REQUER ROM B + PL48 (48 KB de RAM)
>
> Este jogo **não roda no MC-1000 de fábrica de 16 KB**: o
> binário tem ~25,6 KB, carrega em `0x0100` e ocupa a RAM da
> expansão PL48 acima de `0x4000` (BSS até `0x64D3` no RG6 gaming e
> `0x64F5` no CG6 gaming, abaixo da
> janela de VRAM em `0x8000`). É preciso a **placa PL48 com a
> ROM B** conectada. Na partida o programa ainda faz uma prova
> de RAM em `0x7F00`/`0x7F80` e, se ela falhar, mostra
> "REQUER ROM B + PL48" em vez de travar. Um emulador só serve
> se estiver configurado com 48 KB/PL48 — o MC-1000 comum de
> 16 KB do MAME4droid não carrega o jogo inteiro.

Motor no padrão do Jetpac MC-1000: modo de jogo inicializado
(página de variáveis `0x0100–0x01FF` reinicializada, placar
espelhado em MC_SCOREA/B, IRQ da ROM não encadeada), IRQ própria
de 368 Hz só contando ticks com compensação por dt, leitura
direta da matriz do teclado pelo AY-3-8910 (reg7 reescrito a
cada varredura) e desenho incremental (a sala é desenhada na
entrada; por quadro só apaga/redesenha quem se moveu,
restaurando os tiles por baixo).

## Duas versões de vídeo (mesma fonte)

- **RG6/HGR — versão fiel** (`jsw-rg6.wav`): 256×192, 2 cores
  (branco sobre preto), porta `0x80 = 0x9E`, VRAM em `0x8000`,
  1 bit/pixel. Resolução horizontal do Spectrum, cena em linhas
  sobre fundo escuro. Custo declarado: só 2 cores.
- **CG6 — versão colorida redesenhada** (`jsw-cg6.wav`):
  128×192, 4 cores, porta `0x80 = 0x98` (CSS=0:
  verde/amarelo/azul/vermelho), 2 bits/pixel. Fundo azul, Willy
  e itens amarelos (itens piscando em vermelho), guardiões
  vermelhos, plataformas na cor do tema de cada sala, esteiras
  vermelhas. Custo declarado: metade da resolução horizontal.

De cada versão há a fita principal do **modo de jogo**
(`-subtype=gaming`, carregamento por `TLOAD`) e a reserva
**BASIC** (`-basic`, `LOAD` + `RUN`), em `.wav` e `.cas`.

## O jogo

Depois da festa, Willy precisa **recolher os 66 itens**
espalhados pela mansão e **voltar para a cama** do quarto
principal **antes da meia-noite**. O relógio do HUD começa às
**19:00** e anda 1 minuto a cada ~2 segundos (partida de no
máximo ~10 minutos); à meia-noite a governanta vence. Willy
começa no **banheiro**; a **Maria** guarda a cama no quarto
principal vizinho e só sai da frente quando todos os itens
forem recolhidos — encostar nela antes disso mata, como
qualquer guardião.

- **40 salas nomeadas** interligadas numa grade 8×5 (5 andares:
  telhado/torres, quartos, salas, térreo e porão). Sai-se pelas
  laterais, cai-se pelos vãos do piso e sobe-se pulando pelos
  vãos do teto a partir da plataforma mais alta. Cada sala nova
  vale 25 pontos; cada item, 100; vencer rende bônus pelo tempo
  restante. **7 vidas**, renascimento no último ponto seguro
  (chão firme onde Willy esteve), piscando invulnerável por
  instantes, com os itens já recolhidos preservados.
- **66 itens** piscando (garrafas, copos, pratos, chaves, joias,
  livros, velas e sinos), 1–2 por sala.
- **62 guardiões** no total (1–3 por sala), de 8 tipos próprios
  — cozinheiro, pato, monge, serra circular, fantasma, relógio,
  vassoura e morcego — em patrulhas horizontais e verticais,
  mais a Maria. Contato mata.
- **Esteiras** (14 salas) empurram Willy para um dos lados,
  **pisos frágeis** (12 salas) cedem sob os pés, **cordas**
  verticais em 10 salas (agarrar com cima/baixo, subir/descer,
  soltar para o lado ou pulando), **escadas** de degraus em 10
  salas e **perigos** (espinhos/fogo) no chão de várias salas.
- **Queda longa mata**: cair de mais de ~68 pixels (mais de dois
  andares de plataforma) custa uma vida, como no clássico. O
  pulo tem direção fixa (sem corrigir no ar), também como no
  clássico.
- Som AY original: pulo, queda, item, sala nova, morte, vitória
  e meia-noite, mais uma melodia própria na tela de título.

### Mapa da mansão (8×5, do telhado ao porão)

| | | | | | | | |
|---|---|---|---|---|---|---|---|
| Torre Oeste | Telhado Oeste | Chaminé Alta | Telhado Leste | Torre Leste | Observatório | Mirante | Caixa de Água |
| **Quarto Principal** (cama) | **Banheiro** (início) | Quarto de Hóspedes | Biblioteca | Sala de Música | Galeria de Quadros | Quarto das Crianças | Sótão de Brinquedos |
| Hall Superior | Escadaria | Sala de Jantar | Cozinha | Despensa | Lavanderia | Sala de Jogos | Estúdio |
| Hall de Entrada | Sala de Estar | Sala de TV | Garagem | Oficina | Jardim de Inverno | Piscina Coberta | Sauna |
| Adega | Porão Oeste | Fornalha | Túnel de Serviço | Cisterna | Mina Velha | Gruta | Câmara do Tesouro |

Os layouts são originais, gerados deterministicamente por
`tools/gen_rooms.py` (cadeia de plataformas alcançável por
pulos em toda sala, com variações de esteira/frágil/escada/
perigo/corda, guardiões, itens e decoração por tema) e gravados
em `src/rooms.h`.

## Controles

Quem começa o jogo escolhe o modo, porque a tecla **Q é
eletricamente o mesmo ponto do "baixo" do joystick 1** (linha Y1
da matriz: cima=I, baixo=Q, esquerda=Y, direita=1, fogo=9).

| Ação | Teclado (começar por `M`) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Andar | `O` / `P` | esquerda/direita |
| Pular | `Q` (ou `M`/espaço) | cima ou fogo |
| Corda: agarrar/subir | `Q` | cima |
| Corda: descer | `A` | baixo |
| Corda: soltar | `O`/`P` ou pulo | direções ou fogo |
| Título/fim: começar/voltar | `M` | botão de fogo |

Não misture os modos no meio da partida. Se o joystick de tela
do MAME4droid não responder mesmo começando pelo fogo, confira
nas configurações da máquina/DIP switches a opção
**"JOYSTICK A (P1) keyboard mapping" = On** (lembrando que o
jogo exige a configuração de 48 KB/PL48, ver acima).

## Como carregar

Com a **PL48 + ROM B** conectada e o BASIC no prompt `OK`:

1. Monte a fita `jsw-rg6.wav` (fiel) ou `jsw-cg6.wav`
   (colorida) no cassete/emulador e rebobine.
2. Digite **`TLOAD`** e aperte Enter.
3. Dê **Play** na fita e aguarde carregar (são ~25 KB).
4. Na tela de título, comece com **`M`** (teclado) ou com o
   **fogo do joystick** (joystick).

**Se não carregar:** use a reserva BASIC `jsw-rg6-basic.wav` ou
`jsw-cg6-basic.wav`, monte e rebobine do mesmo jeito, digite
**`LOAD`**, dê Play e, no prompt `OK`, digite **`RUN`**.
Confira rebobinar antes de tentar de novo e dar Play depois do
`TLOAD`/`LOAD`.

As fitas foram geradas com `-Cz--fast` (timing rápido, para
emulador); para hardware real, recompilar sem esse flag
(`./build.sh` editando os comandos `zcc`).

## Limites e cortes declarados

- **40 salas** contra as 60+ do original, com layouts e nomes
  próprios (grade regular 8×5 em vez do mapa irregular do
  clássico); **66 itens** contra os 83 do original.
- A corda é **vertical fixa, sem balanço**; não há rampas
  diagonais contínuas (escadas são degraus), nem guardiões que
  atiram, nem a tela de nome/recorde do original (recorde só
  enquanto o programa estiver ligado, placar com teto de
  30.000).
- O piso frágil **se recompõe ao reentrar na sala**; o
  renascimento é no último ponto seguro, não na entrada da
  sala; a Maria sai da frente da cama em vez de bloquear a
  passagem fisicamente.
- A tela de título leva ~2–3 s para desenhar e a troca de sala
  tem uma pausa curta de desenho (C do sccz80); durante a
  partida o desenho é incremental, com o ritmo compensado por
  dt. Um jogador só.

## Testes — o que o smoke prova e o que não prova

`tests/smoke_z80.py` roda o binário gaming de cada versão num
emulador Z80 genérico **configurado para 48 KB/PL48** (RAM
`0x0000–0xBFFF`, pilha em `0xBFFF`, sem BIOS): simula o
AY-3-8910 com a direção do reg7 imposta (começando errada de
propósito), a porta `0x80` e a IRQ de 368 Hz, e lê variáveis do
`.map`. **RG6: 35/35 verificações OK. CG6: 35/35 verificações
OK** — binário acima de 16 KB com BSS acima de `0x4000` e
abaixo da VRAM, prova de RAM da PL48, modo de vídeo, página do
modo de jogo, vetor IM1 próprio, título, partida nos dois modos
de entrada (andar O/P, pular com Q e com o joystick, pousar),
recolher item, trocar de sala pela lateral, esteira empurrando,
piso frágil cedendo, corda agarrando/subindo/soltando, queda
longa matando, guardião matando, renascimento, vitória na cama
com todos os itens, volta ao título e meia-noite encerrando.
`preview-rg6.png` / `preview-cg6.png` (quarto principal) e os
`preview-title-*.png` saem do framebuffer desse teste. Parte
dos cenários usa pokes nas variáveis (posição, itens, relógio e
o gancho `_dbg_warp` de troca de sala) para alcançar cada
mecânica sem jogar a mansão inteira.

**O que ele não prova:** carga da fita, leitura real do
teclado/joystick, ritmo e som no aparelho, nem o comportamento
na PL48/ROM B real — aguardando o teste do Marcelo. Se algo
sair deslocado ou em modo errado, uma foto da tela resolve o
diagnóstico.

## Arquivos

- `src/jetsetwilly.c` — fonte única das duas versões
  (`-DVIDEO_RG6=1` fiel, `-DVIDEO_RG6=0` colorida).
- `src/rooms.h` — as 40 salas geradas (não editar à mão).
- `tools/gen_rooms.py` — gerador determinístico das salas.
- `jsw-rg6.bin` / `.cas` / `.wav` — RG6 principal (modo de
  jogo/TLOAD, 25.555 bytes; BSS até 0x64D3).
- `jsw-rg6-basic.bin` / `.cas` / `.wav` — RG6 reserva
  `LOAD` + `RUN` (25.308 bytes).
- `jsw-cg6.bin` / `.cas` / `.wav` — CG6 principal (modo de
  jogo/TLOAD, 25.589 bytes; BSS até 0x64F5).
- `jsw-cg6-basic.bin` / `.cas` / `.wav` — CG6 reserva
  `LOAD` + `RUN` (25.342 bytes).
- `*.map` — símbolos de cada build (o smoke lê as variáveis).
- `build.sh` — recompila as quatro fitas com o z88dk local do
  projeto do Freeway.
- `tests/smoke_z80.py` — smoke test parametrizado:
  `python3 tests/smoke_z80.py jsw-rg6 rg6` ou
  `python3 tests/smoke_z80.py jsw-cg6 cg6` (regenera as prévias
  da versão).
- `preview-rg6.png`, `preview-cg6.png`, `preview-title-rg6.png`,
  `preview-title-cg6.png` — prévias do framebuffer do smoke.
