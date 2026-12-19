/*
 * SABRE WULF MC-1000 - conversao homebrew para o CCE MC-1000
 * ------------------------------------------------------------
 * REQUER ROM B + PL48 (48 KB DE RAM). NAO RODA NO MC-1000 DE
 * FABRICA DE 16 KB: o binario passa de 16 KB e usa a RAM da
 * expansao PL48 ($4000-$BFFF, com a janela de VRAM em $8000).
 * ------------------------------------------------------------
 * Recriacao ORIGINAL, escrita do zero em C (z88dk, alvo +mc1000),
 * das regras classicas do Sabre Wulf (Ultimate, ZX Spectrum 48K,
 * 1984) a partir de descricoes publicas do jogo: explorador de
 * chapeu e espada atravessa uma selva de telas interligadas,
 * recolhe os 4 pedacos do amuleto, enfrenta animais e nativos,
 * toca flores de efeitos variados e, com o amuleto completo,
 * entra na caverna do guardiao para sair da selva. Nenhum codigo,
 * desenho, mapa ou som do original foi copiado e nenhuma ROM foi
 * usada ou baixada: labirinto, sprites e sons sao proprios,
 * gerados para o hardware do MC-1000.
 * Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.
 *
 * Conjunto "Spectrum 48k - MC 1000" (classicos de 48 KB do ZX
 * Spectrum convertidos exigindo ROM B + PL48). Motor reaproveitado
 * do Jetpac MC-1000 (sequencia ZX Spectrum 16 KB): modo de jogo
 * inicializado (pagina 0x0100-0x01FF, placar espelhado, IRQ da ROM
 * nao encadeada), IRQ propria de 368 Hz so contando ticks, matriz
 * do teclado lida direto pelo AY-3-8910 (reg7 reescrito a cada
 * varredura) e desenho incremental sem piscada.
 *
 * Aproveita os 48 KB: selva de 16x16 = 256 telas interligadas por
 * labirinto gerado na partida (arvore geradora + atalhos, tudo
 * alcancavel), tabela de atributos das 256 telas, mapa de telas
 * visitadas (% explorado), 6 tipos de inimigo, flores de efeito,
 * caverna do guardiao e selvas novas a cada vitoria.
 *
 * DUAS versoes de video da mesma fonte (coordenadas logicas
 * 128x192, escaladas na horizontal):
 *  - CG6 (principal, a cor e a alma do jogo): 128x192, 4 cores,
 *    porta 0x80 = 0x98 (CSS=0: verde/amarelo/azul/vermelho).
 *    Chao verde, copas azuis, explorador amarelo, inimigos e
 *    flores vermelhos/azuis/amarelos conforme o tipo.
 *    Compilar com -DVIDEO_RG6=0.
 *  - RG6/HGR (fiel): 256x192, 2 cores (branco/preto), porta
 *    0x80 = 0x9E, VRAM em 0x8000, 1 bit/pixel; flores e inimigos
 *    se distinguem pela forma. -DVIDEO_RG6=1.
 *
 * Fita principal com -subtype=gaming (TLOAD) e reserva BASIC
 * (LOAD+RUN) de cada versao, sempre com a PL48 conectada.
 *
 * Controles: quem comeca escolhe o modo, porque Q e eletricamente
 * o mesmo ponto do "baixo" do joystick 1 (linha Y1 da matriz:
 * cima=I, baixo=Q, esquerda=Y, direita=1, fogo=9; A tambem fica
 * nessa linha). Comecar com M = teclado (O/P lados, Q sobe,
 * A desce, M/espaco espada); comecar pelo fogo = joystick
 * (direcoes + fogo espada). Nao misturar no meio da partida.
 */

#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <arch/z80.h>

#ifndef VIDEO_RG6
#define VIDEO_RG6 0
#endif

#define MOVE_RIGHT 1
#define MOVE_LEFT  2
#define MOVE_DOWN  4
#define MOVE_UP    8
#define MOVE_FIRE  16

#if VIDEO_RG6
#define SCR_W       256
#define SX          2
#define VIDEO_PORT  0x9E        /* RG6, CSS=1 branco/preto */
#define COL_BG      0
#define COL_FG      1
#define COL_ACC     1
#define COL_DAN     1
#define COL_ITEM    1
#define COL_TEXT    1
#define COL_CANOPY  1
#define COL_TRUNK   1
#define TITLE_SCALE 5
#else
#define SCR_W       128
#define SX          1
#define VIDEO_PORT  0x98        /* CG6, CSS=0 verde/amarelo/azul/vermelho */
#define COL_GREEN   0
#define COL_YELLOW  1
#define COL_BLUE    2
#define COL_RED     3
#define COL_BG      COL_GREEN   /* chao da selva */
#define COL_FG      COL_YELLOW
#define COL_ACC     COL_BLUE
#define COL_DAN     COL_RED
#define COL_ITEM    COL_YELLOW
#define COL_TEXT    COL_YELLOW
#define COL_CANOPY  COL_BLUE
#define COL_TRUNK   COL_RED
#define TITLE_SCALE 3
#endif

#define SCR_H       192
#define HUD_H       16
#define LW          128         /* largura logica */
#define WALL        8           /* espessura da mata da borda */
#define GAP_X0      54          /* abertura N/S: x em [54,74) */
#define GAP_X1      74
#define GAP_Y0      94          /* abertura E/O: y em [94,114) */
#define GAP_Y1      114
#define PL_W        10
#define PL_H        14
#define GRID        16
#define NSCREEN     256
#define MAX_ENEMY   5
#define MAX_OBS     8

static int iabs(int v) { return v < 0 ? -v : v; }

/* retangulo cheio em assembly nos dois formatos de video
 * (bloco reaproveitado do Space Invaders MC-1000 dual CG6/RG6;
 * o wrapper em C recorta antes) */
static void rect_asm(int x, int y, int w, int h, unsigned char c);
#if VIDEO_RG6
#asm
_rect_asm:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)         ; cor
    or a
    ld a,0
    jr z,ra_pat_ok
    ld a,$FF
ra_pat_ok:
    ld (ra_pat),a
    ld a,(ix+6)
    ld (ra_h),a
    ld a,(ix+8)
    ld (ra_w),a
    ld a,(ix+10)
    ld (ra_y),a
    ld a,(ix+12)
    ld (ra_x),a
    pop ix
    ; mascara da primeira e da ultima coluna de bytes
    ld a,(ra_x)
    and 7
    ld e,a
    ld d,0
    ld hl,ra_m1tab
    add hl,de
    ld a,(hl)
    ld (ra_m1),a
    ld a,(ra_x)
    ld b,a
    ld a,(ra_w)
    add a,b
    dec a
    ld (ra_x2),a
    and 7
    ld e,a
    ld d,0
    ld hl,ra_m2tab
    add hl,de
    ld a,(hl)
    ld (ra_m2),a
    ld a,(ra_x2)
    srl a
    srl a
    srl a
    ld b,a
    ld a,(ra_x)
    srl a
    srl a
    srl a
    ld (ra_bx),a
    ld c,a
    ld a,b
    sub c
    ld (ra_n),a
    ; p = $8000 + y*32 + x/8
    ld a,(ra_y)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,$8000
    add hl,de
    ld a,(ra_bx)
    ld e,a
    ld d,0
    add hl,de
    ld (ra_p),hl
ra_row:
    ld hl,(ra_p)
    ld a,(ra_n)
    or a
    jr z,ra_single
    ld a,(ra_m1)
    ld b,a
    cpl
    and (hl)
    ld c,a
    ld a,(ra_pat)
    and b
    or c
    ld (hl),a
    inc hl
    ld a,(ra_n)
    dec a
    jr z,ra_last
    ld b,a
    ld a,(ra_pat)
ra_mid:
    ld (hl),a
    inc hl
    djnz ra_mid
ra_last:
    ld a,(ra_m2)
    ld b,a
    cpl
    and (hl)
    ld c,a
    ld a,(ra_pat)
    and b
    or c
    ld (hl),a
    jr ra_next
ra_single:
    ld a,(ra_m1)
    ld b,a
    ld a,(ra_m2)
    and b
    ld b,a
    cpl
    and (hl)
    ld c,a
    ld a,(ra_pat)
    and b
    or c
    ld (hl),a
ra_next:
    ld hl,(ra_p)
    ld de,32
    add hl,de
    ld (ra_p),hl
    ld a,(ra_h)
    dec a
    ld (ra_h),a
    jr nz,ra_row
    ret
ra_m1tab: db $FF,$7F,$3F,$1F,$0F,$07,$03,$01
ra_m2tab: db $80,$C0,$E0,$F0,$F8,$FC,$FE,$FF
ra_p: dw 0
ra_x: db 0
ra_x2: db 0
ra_y: db 0
ra_w: db 0
ra_h: db 0
ra_pat: db 0
ra_m1: db 0
ra_m2: db 0
ra_bx: db 0
ra_n: db 0
#endasm
#else
#asm
_rect_asm:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)         ; cor: padrao repetido nos 4 pixels
    and 3
    ld b,a
    rlca
    rlca
    or b
    rlca
    rlca
    or b
    rlca
    rlca
    or b
    ld (ra_pat),a
    ld a,(ix+6)
    ld (ra_h),a
    ld a,(ix+8)
    ld (ra_w),a
    ld a,(ix+10)
    ld (ra_y),a
    ld a,(ix+12)
    ld (ra_x),a
    pop ix
    ld a,(ra_x)
    and 3
    ld e,a
    ld d,0
    ld hl,ra_m1tab
    add hl,de
    ld a,(hl)
    ld (ra_m1),a
    ld a,(ra_x)
    ld b,a
    ld a,(ra_w)
    add a,b
    dec a
    ld (ra_x2),a
    and 3
    ld e,a
    ld d,0
    ld hl,ra_m2tab
    add hl,de
    ld a,(hl)
    ld (ra_m2),a
    ld a,(ra_x2)
    srl a
    srl a
    ld b,a
    ld a,(ra_x)
    srl a
    srl a
    ld (ra_bx),a
    ld c,a
    ld a,b
    sub c
    ld (ra_n),a
    ; p = $8000 + y*32 + x/4
    ld a,(ra_y)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,$8000
    add hl,de
    ld a,(ra_bx)
    ld e,a
    ld d,0
    add hl,de
    ld (ra_p),hl
ra_row:
    ld hl,(ra_p)
    ld a,(ra_n)
    or a
    jr z,ra_single
    ld a,(ra_m1)
    ld b,a
    cpl
    and (hl)
    ld c,a
    ld a,(ra_pat)
    and b
    or c
    ld (hl),a
    inc hl
    ld a,(ra_n)
    dec a
    jr z,ra_last
    ld b,a
    ld a,(ra_pat)
ra_mid:
    ld (hl),a
    inc hl
    djnz ra_mid
ra_last:
    ld a,(ra_m2)
    ld b,a
    cpl
    and (hl)
    ld c,a
    ld a,(ra_pat)
    and b
    or c
    ld (hl),a
    jr ra_next
ra_single:
    ld a,(ra_m1)
    ld b,a
    ld a,(ra_m2)
    and b
    ld b,a
    cpl
    and (hl)
    ld c,a
    ld a,(ra_pat)
    and b
    or c
    ld (hl),a
ra_next:
    ld hl,(ra_p)
    ld de,32
    add hl,de
    ld (ra_p),hl
    ld a,(ra_h)
    dec a
    ld (ra_h),a
    jr nz,ra_row
    ret
ra_m1tab: db $FF,$3F,$0F,$03
ra_m2tab: db $C0,$F0,$FC,$FF
ra_p: dw 0
ra_x: db 0
ra_x2: db 0
ra_y: db 0
ra_w: db 0
ra_h: db 0
ra_pat: db 0
ra_m1: db 0
ra_m2: db 0
ra_bx: db 0
ra_n: db 0
#endasm
#endif


static void rect_fill(int x, int y, int w, int h, unsigned char c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCR_W) w = SCR_W - x;
    if (y + h > SCR_H) h = SCR_H - y;
    if (w <= 0 || h <= 0)
        return;
    rect_asm(x, y, w, h, c);
}

/* retangulo em coordenadas logicas (escala horizontal SX) */
static void lrect(int x, int y, int w, int h, unsigned char c)
{
    rect_fill(x * SX, y, w * SX, h, c);
}

static void clear_screen(void)
{
    memset((void *)0x8000, 0x00, 6144);  /* verde no CG6, preto no RG6 */
}

/* ---------------- fonte 3x5 original ---------------- */

struct glyph { char ch; unsigned int bits; };
static const struct glyph font[] = {
    {' ',0x0000}, {'0',0x7B6F}, {'1',0x2C97}, {'2',0x73E7}, {'3',0x72CF}, {'4',0x5BC9},
    {'5',0x79CF}, {'6',0x79EF}, {'7',0x7292}, {'8',0x7BEF}, {'9',0x7BCF}, {'A',0x2BED},
    {'B',0x6BAE}, {'C',0x3923}, {'D',0x6B6E}, {'E',0x79A7}, {'F',0x79A4}, {'G',0x396B},
    {'H',0x5BED}, {'I',0x7497}, {'J',0x126A}, {'K',0x5BAD}, {'L',0x4927}, {'M',0x5F6D},
    {'N',0x5DDD}, {'O',0x2B6A}, {'P',0x6BA4}, {'Q',0x2B73}, {'R',0x6BAD}, {'S',0x388E},
    {'T',0x7492}, {'U',0x5B6F}, {'V',0x5B6A}, {'W',0x5BFD}, {'X',0x5AAD}, {'Y',0x5A92},
    {'Z',0x72A7}, {'+',0x05D0}, {'-',0x01C0}, {'.',0x0002}, {'!',0x2482}, {':',0x0410},
    {'/',0x12A4},
    {0,0}
};

static void draw_text(int x, int y, const char *s, unsigned char c,
                      int scale)
{
    int r, col, start;
    const struct glyph *g;
    for (; *s; s++) {
        g = font;
        while (g->ch && g->ch != *s) g++;
        for (r = 0; r < 5; r++) {
            int row = (g->bits >> (12 - r * 3)) & 7;
            col = 0;
            while (col < 3) {
                if (row & (4 >> col)) {
                    start = col;
                    while (col < 3 && (row & (4 >> col)))
                        col++;
                    rect_fill(x + start * scale, y + r * scale,
                              (col - start) * scale, scale, c);
                } else {
                    col++;
                }
            }
        }
        x += 4 * scale;
    }
}

static int text_w(const char *s, int scale)
{
    return (int)strlen(s) * 4 * scale - scale;
}

static void draw_text_c(int y, const char *s, unsigned char c, int scale)
{
    draw_text((SCR_W - text_w(s, scale)) / 2, y, s, c, scale);
}

static void draw_num(int x, int y, int value, int digits,
                     unsigned char c)
{
    char buf[8];
    int i;
    unsigned int v = value < 0 ? 0 : (unsigned int)value;
    for (i = digits - 1; i >= 0; i--) {
        buf[i] = (char)('0' + v % 10);
        v /= 10;
    }
    buf[digits] = 0;
    draw_text(x, y, buf, c, 1);
}


/* texto pequeno acompanha a escala horizontal (RG6: glifo dobrado,
 * para nao ficar miudo em 256 px); titulos ja tem escala propria */
static void ltext(int x, int y, const char *s, unsigned char c, int scale)
{
    draw_text(x * SX, y, s, c, scale == 1 ? SX : scale);
}
static void ltext_c(int y, const char *s, unsigned char c, int scale)
{
    int sc = scale == 1 ? SX : scale;
    draw_text((SCR_W - text_w(s, sc)) / 2, y, s, c, sc);
}
static void lnum(int x, int y, int value, int digits, unsigned char c)
{
    char buf[8];
    int i;
    unsigned int v = value < 0 ? 0 : (unsigned int)value;
    for (i = digits - 1; i >= 0; i--) {
        buf[i] = (char)('0' + v % 10);
        v /= 10;
    }
    buf[digits] = 0;
    draw_text(x * SX, y, buf, c, SX);
}

/* ---------------- som (AY-3-8910) ----------------
 * Canal A: efeitos. Ruido no canal C: golpes e mortes.
 * Mixer 0x5C: IOA saida (bit6=1), IOB entrada (bit7=0). A
 * varredura da matriz reescreve este mesmo valor no reg7.
 * Efeitos: 1 espada 2 morte de inimigo 3 pegar pedaco/flor
 * 4 vitoria parcial 5 morte do explorador 6 vida extra/flor boa
 * 7 guardiao/vitoria da selva. */
#define AY_MIXER 0x5C

static int sfx_frames;
static int sfx_kind;    /* 1 laser 2 explosao 3 pegar 4 entregar
                           5 morte 6 vida extra 7 decolagem */

static void ay_write(unsigned char reg, unsigned char val)
{
    z80_outp(0x20, reg);
    z80_outp(0x60, val);
}

static void ay_tone(int chan, int period, int vol)
{
    ay_write((unsigned char)(chan * 2), (unsigned char)(period & 0xFF));
    ay_write((unsigned char)(chan * 2 + 1),
             (unsigned char)((period >> 8) & 0x0F));
    ay_write((unsigned char)(8 + chan), (unsigned char)vol);
}

static void ay_noise(int period, int vol)
{
    ay_write(6, (unsigned char)(period & 0x1F));
    ay_write(10, (unsigned char)vol);
}

static void sound_off(void)
{
    ay_tone(0, 0, 0);
    ay_tone(1, 0, 0);
    ay_noise(16, 0);
    sfx_frames = 0;
}

static void ay_init(void)
{
    ay_write(7, AY_MIXER);
    ay_tone(2, 0, 0);
    sound_off();
}

static const unsigned char sfx_len[8] = { 0,7,16,8,14,36,48,60 };
static const int sfx_base[8] = { 0,720,228,78,95,716,0,120 };
static const signed char sfx_slope[8] = { 0,-90,12,14,0,-16,0,3 };
static const unsigned char sfx_vol[8] = { 0,10,8,9,10,12,11,9 };

static void sfx_start(int kind)
{
    sfx_kind = kind;
    sfx_frames = sfx_len[kind];
}

/* noise_vol: 0 silencio, ~6 empuxo, ~12 explosao/decolagem */
static void sfx_tick(int dt, int noise_vol)
{
    if (sfx_frames > 0) {
        sfx_frames -= dt;
        if (sfx_frames <= 0) {
            ay_tone(0, 0, 0);
        } else if (sfx_kind == 6) {
            static const int notes[6] = { 255, 191, 152, 127, 95, 76 };
            ay_tone(0, notes[(48 - sfx_frames) / 8], 11);
        } else if (sfx_kind == 4) {
            ay_tone(0, sfx_frames > 7 ? 152 : 95, 10);
        } else {
            ay_tone(0, sfx_base[sfx_kind] +
                    sfx_slope[sfx_kind] * sfx_frames,
                    sfx_vol[sfx_kind]);
        }
    }
    ay_noise(7, noise_vol);
}


/* ---------------- entrada: matriz direta pelo AY ----------------
 * Y1 (0xFD): A=01 I/joy-cima=02 Q/joy-baixo=04 Y/joy-esq=08
 *            1/joy-dir=10 9/fogo=20
 * Y0 (0xFE): P=04   Y5 (0xDF): M=02   Y7 (0x7F): O=02
 * Y4 (0xEF): espaco=08
 * No modo teclado Q sobe e A desce; no modo joystick o mesmo
 * ponto eletrico de Q e o "baixo" do manche. */
static unsigned char scan_line(unsigned char latch)
{
    z80_outp(0x20, 7);
    z80_outp(0x60, AY_MIXER);
    z80_outp(0x20, 14);
    z80_outp(0x60, latch);
    z80_outp(0x20, 15);
    return (unsigned char)~z80_inp(0x40);
}

int control_joystick_mode;
static int input_fire_joy;
static int input_fire_key;

static int read_input(void)
{
    int input = 0;
    unsigned char y1 = scan_line(0xFD);
    if (control_joystick_mode) {
        if (y1 & 0x02) input |= MOVE_UP;
        if (y1 & 0x04) input |= MOVE_DOWN;   /* Q eletrico = baixo */
        if (y1 & 0x08) input |= MOVE_LEFT;
        if (y1 & 0x10) input |= MOVE_RIGHT;
    } else {
        if (y1 & 0x06) input |= MOVE_UP;     /* Q (ou I) sobe */
        if (y1 & 0x01) input |= MOVE_DOWN;   /* A desce */
        if (scan_line(0x7F) & 0x02) input |= MOVE_LEFT;   /* O */
        if (scan_line(0xFE) & 0x04) input |= MOVE_RIGHT;  /* P */
    }
    input_fire_joy = (y1 & 0x20) != 0;       /* fogo ou 9 */
    input_fire_key = 0;
    if (scan_line(0xDF) & 0x02) input_fire_key = 1;       /* M */
    if (scan_line(0xEF) & 0x08) input_fire_key = 1;       /* espaco */
    if (input_fire_joy || input_fire_key) input |= MOVE_FIRE;
    return input;
}

/* IRQ propria de 368 Hz, sem encadear a da ROM */
volatile unsigned int ticks;
static unsigned int next_frame;

extern void tick_isr(void);
#asm
_tick_isr:
    push    hl
    ld      hl, (_ticks)
    inc     hl
    ld      (_ticks), hl
    pop     hl
    ei
    reti
#endasm

static void frame_wait(void)
{
    unsigned int guard = 0;
    next_frame += 12;                   /* ~30 fps */
    if ((int)(ticks - next_frame) > 12)
        next_frame = ticks;
    while ((int)(ticks - next_frame) < 0) {
        if (++guard > 20000U) {
            next_frame = ticks;
            break;
        }
    }
}


/* tabela de atributos das 256 telas (bioma, flor, sementes de
 * obstaculos e inimigos): dados proprios gerados para esta
 * conversao, um dos usos da RAM extra da PL48. */
static const unsigned char screen_attr[NSCREEN][8] = {
    {0,0,0,0,0,0,0,0},
    {177,155,121,119,55,227,158,9},
    {98,54,243,239,110,198,60,3},
    {19,209,109,102,166,170,218,13},
    {196,108,230,222,221,141,120,7},
    {117,7,96,86,21,113,23,1},
    {38,162,218,205,76,84,181,11},
    {215,61,83,69,132,56,83,5},
    {136,216,205,188,187,27,241,15},
    {57,115,71,52,243,255,143,8},
    {234,14,192,172,42,226,46,2},
    {155,169,58,35,98,198,204,12},
    {76,68,180,155,153,169,106,6},
    {253,223,45,18,209,141,8,0},
    {174,122,167,138,8,112,167,10},
    {95,21,33,2,64,84,69,4},
    {16,177,155,121,119,55,227,14},
    {193,76,20,241,175,26,129,8},
    {114,231,142,104,230,254,31,1},
    {35,130,8,224,30,225,190,11},
    {212,29,129,88,85,197,92,5},
    {133,184,251,207,140,168,250,15},
    {54,83,117,71,196,140,152,9},
    {231,238,238,190,251,111,54,3},
    {152,137,104,54,51,83,213,13},
    {73,36,226,174,106,54,115,7},
    {250,191,91,37,162,26,17,1},
    {171,90,213,157,217,253,175,10},
    {92,245,79,20,17,225,78,4},
    {13,144,201,140,72,196,236,14},
    {190,43,66,4,128,168,138,8},
    {111,198,188,123,183,139,40,2},
    {32,98,54,243,239,110,198,12},
    {209,253,175,106,38,82,101,6},
    {130,152,41,226,94,53,3,0},
    {51,51,163,90,149,25,161,10},
    {228,206,28,209,205,252,63,3},
    {149,105,150,73,4,224,222,13},
    {70,4,16,193,60,195,124,7},
    {247,159,137,56,115,167,26,1},
    {168,58,3,176,171,138,184,11},
    {89,213,125,39,226,110,86,5},
    {10,112,247,159,25,81,245,15},
    {187,11,112,23,81,53,147,9},
    {108,166,234,142,136,24,49,3},
    {29,65,100,6,192,252,207,12},
    {206,220,221,125,247,223,109,6},
    {127,119,87,245,47,194,12,0},
    {48,19,209,109,102,166,170,10},
    {225,174,74,228,158,137,72,4},
    {146,73,196,92,213,109,230,14},
    {67,228,62,211,13,80,133,8},
    {244,127,183,75,68,52,35,2},
    {165,26,49,195,124,23,193,12},
    {86,181,171,58,179,251,95,5},
    {7,80,37,178,235,222,253,15},
    {184,235,158,41,34,194,156,9},
    {105,134,24,161,90,165,58,3},
    {26,33,146,25,145,137,216,13},
    {203,188,11,144,201,108,118,7},
    {124,87,133,8,0,80,21,1},
    {45,242,255,127,55,51,179,11},
    {222,141,120,247,111,22,81,5},
    {143,40,242,111,166,250,239,14},
    {64,196,108,230,222,221,141,8},
    {241,95,229,94,21,193,44,2},
    {162,250,95,213,77,164,202,12},
    {83,149,217,77,132,136,104,6},
    {4,48,83,197,188,107,6,0},
    {181,203,204,60,243,79,164,10},
    {102,102,70,180,43,50,67,4},
    {23,1,192,44,98,22,225,14},
    {200,156,57,163,154,249,127,7},
    {121,55,179,27,209,221,29,1},
    {42,210,45,146,9,192,188,11},
    {219,109,166,10,64,164,90,5},
    {140,8,32,130,120,135,248,15},
    {61,163,154,249,175,106,150,9},
    {238,62,19,113,231,78,52,3},
    {159,217,141,232,30,49,211,13},
    {80,117,7,96,86,21,113,7},
    {1,16,129,216,141,248,15,0},
    {178,171,250,79,196,220,173,10},
    {99,70,116,199,252,191,75,4},
    {20,225,238,62,51,163,234,14},
    {197,124,103,182,107,134,136,8},
    {118,23,225,46,162,106,38,2},
    {39,178,91,165,218,77,196,12},
    {216,77,212,29,17,49,99,6},
    {137,232,78,148,73,20,1,0},
    {58,131,200,12,128,248,159,9},
    {235,30,65,132,184,219,61,3},
    {156,185,187,251,239,190,219,13},
    {77,84,53,115,39,162,122,7},
    {254,239,174,234,94,133,24,1},
    {175,138,40,98,150,105,182,11},
    {96,38,162,218,205,76,84,5},
    {17,193,28,81,5,48,243,15},
    {194,92,149,201,60,19,145,9},
    {115,247,15,64,116,247,47,2},
    {36,146,137,184,171,218,205,12},
    {213,45,2,48,227,190,107,6},
    {134,200,124,167,26,161,10,0},
    {55,99,246,31,81,133,168,10},
    {232,254,111,150,137,104,70,4},
    {153,153,233,14,192,76,228,14},
    {74,52,99,134,248,47,130,8},
    {251,207,220,253,47,18,33,2},
    {172,106,86,117,103,246,191,11},
    {93,5,208,237,158,217,93,5},
    {14,160,74,100,214,189,251,15},
    {191,59,195,220,13,160,154,9},
    {112,215,61,83,69,132,56,3},
    {33,114,183,203,124,103,214,13},
    {210,13,48,67,180,75,116,7},
    {131,168,170,186,235,46,18,1},
    {52,67,36,50,35,18,177,11},
    {229,222,157,169,90,245,79,4},
    {150,121,23,33,146,217,237,14},
    {71,20,145,153,201,188,139,8},
    {248,175,10,16,1,160,42,2},
    {169,74,132,136,56,131,200,12},
    {90,229,254,255,111,102,102,6},
    {11,128,120,119,167,74,4,0},
    {188,27,241,239,222,45,162,10},
    {109,182,107,102,22,17,65,4},
    {30,81,229,222,77,244,223,13},
    {207,236,94,85,133,216,125,7},
    {128,136,216,205,188,187,27,1},
    {49,35,82,69,244,159,185,11},
    {226,190,203,188,43,130,88,5},
    {147,89,69,52,99,102,246,15},
    {68,244,191,171,154,73,148,9},
    {245,143,56,35,210,45,50,3},
    {166,42,178,155,9,16,209,13},
    {87,197,44,18,65,244,111,6},
    {8,96,166,138,120,215,13,0},
    {185,251,31,1,176,187,171,10},
    {106,150,153,121,231,158,73,4},
    {27,49,19,241,31,129,232,14},
    {204,204,140,104,86,101,134,8},
    {125,103,6,224,142,72,36,2},
    {46,2,128,88,197,44,194,12},
    {223,157,249,207,252,15,96,6},
    {144,57,115,71,52,243,255,15},
    {65,212,237,190,107,214,157,9},
    {242,111,102,54,163,186,59,3},
    {163,10,224,174,218,157,217,13},
    {84,165,90,37,18,129,120,7},
    {5,64,212,157,73,100,22,1},
    {182,219,77,20,129,72,180,11},
    {103,118,199,140,184,43,82,5},
    {24,17,65,4,240,15,240,15},
    {201,172,186,123,39,242,143,8},
    {122,71,52,243,95,213,45,2},
    {43,226,174,106,150,185,203,12},
    {220,125,39,226,206,156,105,6},
    {141,24,161,90,5,128,8,0},
    {62,179,27,209,61,99,166,10},
    {239,78,148,73,116,71,68,4},
    {160,234,14,192,172,42,226,14},
    {81,133,136,56,227,14,128,8},
    {2,32,2,176,27,241,31,1},
    {179,187,123,39,82,213,189,11},
    {100,86,245,159,137,184,91,5},
    {21,241,111,22,193,156,249,15},
    {198,140,232,142,248,127,151,9},
    {119,39,98,6,48,99,54,3},
    {40,194,220,125,103,70,212,13},
    {217,93,85,245,159,41,114,7},
    {138,248,207,108,214,13,16,1},
    {59,147,73,228,14,240,175,10},
    {236,46,194,92,69,212,77,4},
    {157,201,60,211,125,183,235,14},
    {78,100,182,75,180,155,137,8},
    {255,255,47,194,236,126,39,2},
    {176,155,169,58,35,98,198,12},
    {97,54,35,178,91,69,100,6},
    {18,209,157,41,146,41,2,0},
    {195,108,22,161,202,12,160,10},
    {116,7,144,25,1,240,63,3},
    {37,162,10,144,57,211,221,13},
    {214,61,131,8,112,183,123,7},
    {135,216,253,127,167,154,25,1},
    {56,115,119,247,223,125,183,11},
    {233,14,240,111,22,97,86,5},
    {154,169,106,230,78,68,244,15},
    {75,68,228,94,133,40,146,9},
    {252,223,93,213,189,11,48,3},
    {173,122,215,77,244,239,206,12},
    {94,21,81,197,44,210,109,6},
    {15,176,203,60,99,182,11,0},
    {192,76,68,180,155,153,169,10},
    {113,231,190,43,210,125,71,4},
    {34,130,56,163,10,96,230,14},
    {211,29,177,27,65,68,132,8},
    {132,184,43,146,121,39,34,2},
    {53,83,165,10,176,11,192,12},
    {230,238,30,129,232,238,94,5},
    {151,137,152,249,31,209,253,15},
    {72,36,18,113,87,181,155,9},
    {249,191,139,232,142,152,57,3},
    {170,90,5,96,198,124,215,13},
    {91,245,127,215,253,95,117,7},
    {12,144,249,79,52,67,20,1},
    {189,43,114,199,108,38,178,11},
    {110,198,236,62,163,10,80,5},
    {31,97,102,182,219,237,238,14},
    {208,253,223,45,18,209,141,8},
    {129,152,89,165,74,180,43,2},
    {50,51,211,29,129,152,201,12},
    {227,206,76,148,185,123,103,6},
    {148,105,198,12,240,95,5,0},
    {69,4,64,132,40,66,164,10},
    {246,159,185,251,95,37,66,4},
    {167,58,51,115,151,9,224,14},
    {88,213,173,234,206,236,126,7},
    {9,112,39,98,6,208,29,1},
    {186,11,160,218,61,179,187,11},
    {107,166,26,81,117,151,89,5},
    {28,65,148,201,172,122,247,15},
    {205,220,13,64,228,94,149,9},
    {126,119,135,184,27,65,52,3},
    {47,18,1,48,83,37,210,13},
    {224,174,122,167,138,8,112,7},
    {145,73,244,31,193,236,14,0},
    {66,228,110,150,249,207,172,10},
    {243,127,231,14,48,179,75,4},
    {164,26,97,134,104,150,233,14},
    {85,181,219,253,159,121,135,8},
    {6,80,85,117,215,93,37,2},
    {183,235,206,236,14,64,196,12},
    {104,134,72,100,70,36,98,6},
    {25,33,194,220,125,7,0,0},
    {202,188,59,83,181,235,158,9},
    {123,87,181,203,236,206,60,3},
    {44,242,47,66,36,178,219,13},
    {221,141,168,186,91,149,121,7},
    {142,40,34,50,147,121,23,1},
    {63,195,156,169,202,92,181,11},
    {240,95,21,33,2,64,84,5},
    {161,250,143,152,57,35,242,15},
    {82,149,9,16,113,7,144,9},
    {3,48,131,136,168,234,46,2},
    {180,203,252,255,223,205,204,12},
    {101,102,118,119,23,177,107,6},
    {22,1,240,239,78,148,9,0},
    {199,156,105,102,134,120,167,10},
    {120,55,227,222,189,91,69,4},
    {41,210,93,85,245,63,227,14},
    {218,109,214,205,44,34,130,8},
    {139,8,80,69,100,6,32,2},
    {60,163,202,188,155,233,190,11},
    {237,62,67,52,211,205,92,5},
    {158,217,189,171,10,176,251,15},
    {79,116,55,35,66,148,153,9},
};

/* ---------------- estado do jogo ----------------
 * Posicoes em ponto fixo de 4 bits (1/16 de pixel logico).
 * game_state: 0 titulo, 1 jogando, 4 morrendo, 5 fim de jogo,
 * 6 selva vencida (caverna do guardiao).
 * Efeitos de flor: 0 nenhum, 1 paralisia, 2 controles invertidos,
 * 3 velocidade, 4 imunidade. */

int score, hi_score;
int lives, level, amulet, explored, cur_screen;
int player_x, player_y;         /* pixel logico (smoke) */
int enemies_alive, kills, swings, game_state;
int effect, effect_timer, invuln, facing;
int dbg_enemy_x, dbg_enemy_y;   /* 1o inimigo ativo (smoke) */
int dbg_reachable;              /* telas alcancaveis no labirinto */
int dbg_exit_screen;            /* tela da caverna do guardiao */
int dbg_flower_screen;          /* 1a tela com flor (smoke) */
int dbg_piece0_screen;          /* tela do 1o pedaco (smoke) */
int screen_dirty;               /* forca recarregar a tela (smoke) */
int dbg_exits;                  /* passagens da tela atual (smoke) */
int dbg_enemy_type;             /* tipo do 1o inimigo ativo (smoke) */
int dbg_flower_x, dbg_flower_y, dbg_flower_type;
int pl_fx, pl_fy;               /* explorador, ponto fixo (smoke) */

static unsigned char exits_mask[NSCREEN];
static unsigned char visited[NSCREEN / 8];
static unsigned char flower_taken[NSCREEN / 8];
static int piece_screen[4];
static int piece_taken[4];
static int exit_screen, start_screen;
static int entry_x, entry_y;
static int hud_dirty, frame_no, state_timer, next_extra;
static int prev_input, swing_timer, swing_dir;
static int need_static, pl_drawn, prev_pl_x, prev_pl_y;
static int sword_drawn, prev_sword_x, prev_sword_y;
static unsigned int rng_state;

static unsigned int rnd(void)
{
    rng_state = rng_state * 25173U + 13849U;
    return (rng_state >> 8) & 0xFF;
}

static void mirror_score(void)
{
    *(volatile unsigned char *)0x0123 =
        (unsigned char)((score / 10) & 0xFF);
    *(volatile unsigned char *)0x0124 =
        (unsigned char)((hi_score / 10) & 0xFF);
}

static void add_score(int points)
{
    score += points;
    if (score > 30000)
        score = 30000;                  /* teto do int de 16 bits */
    hud_dirty = 1;
    mirror_score();
    if (score >= next_extra) {
        next_extra += 5000;
        lives++;
        sfx_start(6);
    }
}

static int overlap(int ax0, int ay0, int aw, int ah,
                   int bx0, int by0, int bw, int bh)
{
    if (ax0 + aw <= bx0) return 0;
    if (bx0 + bw <= ax0) return 0;
    if (ay0 + ah <= by0) return 0;
    if (by0 + bh <= ay0) return 0;
    return 1;
}

/* ---------------- labirinto da selva ----------------
 * Arvore geradora por busca em profundidade iterativa sobre a
 * grade 16x16, mais atalhos removendo paredes: as 256 telas sao
 * alcancaveis por construcao (conferido por BFS em dbg_reachable).
 * Pedacos do amuleto: tela mais distante em cada quadrante.
 * Caverna: tela mais distante do inicio. */

static const signed char dir_dx[4] = { 0, 1, 0, -1 };   /* N E S O */
static const signed char dir_dy[4] = { -1, 0, 1, 0 };
static const unsigned char dir_bit[4] = { 1, 2, 4, 8 };

static int dist_map[NSCREEN];

static void bfs_distances(int from)
{
    static int queue[NSCREEN];
    int qh = 0, qt = 0, i, cur, d, nx, ny, ns;
    for (i = 0; i < NSCREEN; i++)
        dist_map[i] = -1;
    dist_map[from] = 0;
    queue[qt++] = from;
    while (qh < qt) {
        cur = queue[qh++];
        for (d = 0; d < 4; d++) {
            if (!(exits_mask[cur] & dir_bit[d]))
                continue;
            nx = (cur & 15) + dir_dx[d];
            ny = (cur >> 4) + dir_dy[d];
            if (nx < 0 || nx > 15 || ny < 0 || ny > 15)
                continue;
            ns = ny * 16 + nx;
            if (dist_map[ns] < 0) {
                dist_map[ns] = dist_map[cur] + 1;
                queue[qt++] = ns;
            }
        }
    }
    dbg_reachable = qt;
}

static void gen_jungle(void)
{
    static unsigned char seen[NSCREEN];
    static int stack[NSCREEN];
    int sp = 0, i, cur, d, nx, ny, ns, tries;
    for (i = 0; i < NSCREEN; i++) {
        exits_mask[i] = 0;
        seen[i] = 0;
        visited[i >> 3] = 0;
        flower_taken[i >> 3] = 0;
    }
    start_screen = 8 * 16 + 8;
    seen[start_screen] = 1;
    stack[sp++] = start_screen;
    while (sp > 0) {
        int opts[4], nopts = 0;
        cur = stack[sp - 1];
        for (d = 0; d < 4; d++) {
            nx = (cur & 15) + dir_dx[d];
            ny = (cur >> 4) + dir_dy[d];
            if (nx < 0 || nx > 15 || ny < 0 || ny > 15)
                continue;
            if (!seen[ny * 16 + nx])
                opts[nopts++] = d;
        }
        if (nopts == 0) {
            sp--;
            continue;
        }
        d = opts[rnd() % (unsigned int)nopts];
        nx = (cur & 15) + dir_dx[d];
        ny = (cur >> 4) + dir_dy[d];
        ns = ny * 16 + nx;
        exits_mask[cur] |= dir_bit[d];
        exits_mask[ns] |= dir_bit[(d + 2) & 3];
        seen[ns] = 1;
        stack[sp++] = ns;
    }
    /* atalhos: abre passagens extras (selva, nao labirinto puro) */
    for (tries = 0; tries < 40; tries++) {
        cur = rnd();
        d = rnd() & 3;
        nx = (cur & 15) + dir_dx[d];
        ny = (cur >> 4) + dir_dy[d];
        if (nx < 0 || nx > 15 || ny < 0 || ny > 15)
            continue;
        ns = ny * 16 + nx;
        exits_mask[cur] |= dir_bit[d];
        exits_mask[ns] |= dir_bit[(d + 2) & 3];
    }
    bfs_distances(start_screen);
    /* caverna do guardiao: tela mais distante do inicio */
    exit_screen = start_screen;
    for (i = 0; i < NSCREEN; i++)
        if (dist_map[i] > dist_map[exit_screen])
            exit_screen = i;
    dbg_exit_screen = exit_screen;
    /* um pedaco do amuleto no fundo de cada quadrante */
    for (d = 0; d < 4; d++) {
        int best = -1;
        for (i = 0; i < NSCREEN; i++) {
            int qx = (i & 15) >= 8 ? 1 : 0;
            int qy = (i >> 4) >= 8 ? 1 : 0;
            int q;
            if (i == start_screen || i == exit_screen)
                continue;
            for (q = 0; q < d; q++)
                if (piece_screen[q] == i)
                    break;
            if (q < d)
                continue;
            if (qx != (d & 1) || qy != (d >> 1))
                continue;
            if (best < 0 || dist_map[i] > dist_map[best])
                best = i;
        }
        piece_screen[d] = best;
        piece_taken[d] = 0;
    }
    dbg_piece0_screen = piece_screen[0];
    dbg_flower_screen = -1;
    for (i = 0; i < NSCREEN; i++) {
        if (i != start_screen && (screen_attr[i][1] % 5) == 0) {
            dbg_flower_screen = i;
            break;
        }
    }
    amulet = 0;
    explored = 0;
}

/* flor da tela atual: tipo 0..3 ou -1; posicao fora dos corredores */
static int flower_type, flower_x, flower_y;
static void compute_flower(int scr)
{
    if (scr == start_screen || scr == exit_screen ||
        (screen_attr[scr][1] % 5) != 0 ||
        (flower_taken[scr >> 3] & (1 << (scr & 7)))) {
        flower_type = -1;
        dbg_flower_type = -1;
        dbg_flower_x = -1;
        dbg_flower_y = -1;
        return;
    }
    flower_type = screen_attr[scr][2] & 3;
    flower_x = 20 + (screen_attr[scr][3] % 80);
    flower_y = 30 + (screen_attr[scr][4] % 130);
    if (flower_x > 44 && flower_x < 84)
        flower_x = flower_x < 64 ? 30 : 92;
    if (flower_y > 84 && flower_y < 124)
        flower_y = flower_y < 104 ? 56 : 140;
    dbg_flower_x = flower_x;
    dbg_flower_y = flower_y;
    dbg_flower_type = flower_type;
}

/* obstaculos da tela atual (arvores e pedras), fora dos corredores
 * das aberturas para nunca selar uma passagem */
static int obs_x[MAX_OBS], obs_y[MAX_OBS], obs_w[MAX_OBS],
           obs_h[MAX_OBS], obs_kind[MAX_OBS], obs_n;

static void compute_obstacles(int scr)
{
    int i, x, y, w, h;
    obs_n = 0;
    for (i = 0; i < MAX_OBS; i++) {
        unsigned int a = screen_attr[scr][i & 7];
        unsigned int b = screen_attr[(scr + 37 + i * 61) & 255][(i + 3) & 7];
        x = 14 + (int)((a * 7 + i * 29) % 92);
        y = 26 + (int)((b * 5 + i * 37) % 138);
        w = 10 + (int)(a & 7);
        h = 12 + (int)(b & 7);
        if (x + w > GAP_X0 - 2 && x < GAP_X1 + 2)
            continue;                   /* corredor N/S livre */
        if (y + h > GAP_Y0 - 2 && y < GAP_Y1 + 2)
            continue;                   /* corredor E/O livre */
        if (flower_type >= 0 &&
            overlap(x, y, w, h, flower_x - 4, flower_y - 4, 16, 16))
            continue;
        if (scr == exit_screen && y < 60)
            continue;                   /* frente da caverna livre */
        obs_x[obs_n] = x;
        obs_y[obs_n] = y;
        obs_w[obs_n] = w;
        obs_h[obs_n] = h;
        obs_kind[obs_n] = (a >> 3) & 1; /* 0 arvore, 1 pedra */
        obs_n++;
    }
}

static int blocked_at(int x, int y, int w, int h)
{
    int i;
    unsigned char ex = exits_mask[cur_screen];
    /* mata das bordas, com abertura onde ha passagem */
    if (x < WALL && !((ex & 8) && y + h > GAP_Y0 && y < GAP_Y1))
        return 1;
    if (x + w > LW - WALL &&
        !((ex & 2) && y + h > GAP_Y0 && y < GAP_Y1))
        return 1;
    if (y < HUD_H + WALL &&
        !((ex & 1) && x + w > GAP_X0 && x < GAP_X1))
        return 1;
    if (y + h > SCR_H - WALL &&
        !((ex & 4) && x + w > GAP_X0 && x < GAP_X1))
        return 1;
    for (i = 0; i < obs_n; i++)
        if (overlap(x, y, w, h, obs_x[i], obs_y[i],
                    obs_w[i], obs_h[i]))
            return 1;
    if (cur_screen == exit_screen && amulet < 4 &&
        overlap(x, y, w, h, 52, HUD_H + 4, 24, 26))
        return 1;                       /* guardiao barra a caverna */
    return 0;
}

/* ---------------- inimigos ----------------
 * 0 cobra (vagueia) 1 aranha (persegue devagar) 2 nativo
 * (persegue) 3 hipopotamo (invulneravel, investe na horizontal)
 * 4 morcego (vagueia rapido) 5 escorpiao (vagueia, veloz).
 * A espada mata todos menos o hipopotamo (e o guardiao). */

struct enemy {
    char active, type, drawn, dir;
    int x, y;                   /* ponto fixo */
    int px, py;                 /* pixel desenhado */
    int t;                      /* relogio de mudanca de rumo */
};
static struct enemy enemies[MAX_ENEMY];
static int respawn_timer;

static void spawn_enemies(int scr)
{
    int i, n;
    n = 2 + (screen_attr[scr][5] % 3);
    if (level > 1 && n < MAX_ENEMY)
        n++;
    if (scr == start_screen)
        n = 1;
    for (i = 0; i < MAX_ENEMY; i++) {
        struct enemy *e = &enemies[i];
        e->active = i < n;
        e->drawn = 0;
        e->type = (char)((screen_attr[scr][6] + i * 2 +
                          screen_attr[(scr + i * 91) & 255][7]) % 6);
        e->x = (18 + (int)((screen_attr[scr][i & 7] * 11 + i * 31) % 88)) << 4;
        e->y = (34 + (int)((screen_attr[(scr + 53) & 255][i & 7] * 7 +
                            i * 41) % 128)) << 4;
        if (iabs((e->x >> 4) - player_x) < 28 &&
            iabs((e->y >> 4) - player_y) < 28)
            e->x = ((e->x >> 4) < 64 ? 104 : 16) << 4;
        e->dir = (char)(rnd() & 3);
        e->t = 20 + (int)(rnd() & 31);
        e->px = e->x >> 4;
        e->py = e->y >> 4;
    }
    respawn_timer = 0;
}

static void count_enemies(void)
{
    int i;
    enemies_alive = 0;
    dbg_enemy_x = -1;
    dbg_enemy_y = -1;
    dbg_enemy_type = -1;
    for (i = 0; i < MAX_ENEMY; i++) {
        if (!enemies[i].active)
            continue;
        enemies_alive++;
        if (dbg_enemy_x < 0) {
            dbg_enemy_x = enemies[i].x >> 4;
            dbg_enemy_y = enemies[i].y >> 4;
            dbg_enemy_type = enemies[i].type;
        }
    }
}

static int enemy_speed(int type)
{
    static const unsigned char base[6] = { 10, 9, 13, 12, 15, 14 };
    int s = base[type] + (level - 1) * 2;
    return s > 24 ? 24 : s;             /* 1/16 px por passo */
}

static void update_enemies(void)
{
    int i;
    for (i = 0; i < MAX_ENEMY; i++) {
        struct enemy *e = &enemies[i];
        int sp, nx, ny, cx, cy;
        if (!e->active)
            continue;
        sp = enemy_speed(e->type);
        cx = (e->x >> 4) + 5;
        cy = (e->y >> 4) + 4;
        if (e->type == 1 || e->type == 2) {
            /* persegue pelo eixo de maior distancia */
            if (iabs(player_x + 4 - cx) > iabs(player_y + 6 - cy))
                e->dir = player_x + 4 > cx ? 1 : 3;
            else
                e->dir = player_y + 6 > cy ? 2 : 0;
        } else if (e->type == 3) {
            /* hipopotamo: patrulha e investe alinhado com o explorador */
            if (iabs(player_y + 6 - cy) < 8)
                e->dir = player_x + 4 > cx ? 1 : 3;
            if (iabs(player_y + 6 - cy) < 8)
                sp = 26;
            else if (e->dir == 0 || e->dir == 2)
                e->dir = (e->x >> 4) < 64 ? 1 : 3;
        } else {
            if (--e->t <= 0) {
                e->dir = (char)(rnd() & 3);
                e->t = 25 + (int)(rnd() & 31);
            }
        }
        nx = e->x + dir_dx[e->dir] * sp;
        ny = e->y + dir_dy[e->dir] * sp;
        if (!blocked_at(nx >> 4, ny >> 4, 10, 8)) {
            e->x = nx;
            e->y = ny;
        } else if (e->type != 1 && e->type != 2) {
            e->dir = (char)((e->dir + 1 + (rnd() & 1)) & 3);
            e->t = 20;
        } else {
            /* perseguidor encostado em obstaculo contorna pelo outro eixo */
            int alt = (e->dir & 1) ? (player_y + 6 > cy ? 2 : 0)
                                   : (player_x + 4 > cx ? 1 : 3);
            nx = e->x + dir_dx[alt] * sp;
            ny = e->y + dir_dy[alt] * sp;
            if (!blocked_at(nx >> 4, ny >> 4, 10, 8)) {
                e->x = nx;
                e->y = ny;
            }
        }
        if (e->x < (WALL << 4)) e->x = WALL << 4;
        if (e->x > ((LW - WALL - 10) << 4)) e->x = (LW - WALL - 10) << 4;
        if (e->y < ((HUD_H + WALL) << 4)) e->y = (HUD_H + WALL) << 4;
        if (e->y > ((SCR_H - WALL - 8) << 4)) e->y = (SCR_H - WALL - 8) << 4;
    }
    count_enemies();
    if (enemies_alive == 0 && respawn_timer == 0)
        respawn_timer = 240;            /* a selva repovoa a tela */
    if (respawn_timer > 0 && --respawn_timer == 0)
        spawn_enemies(cur_screen);
}

/* ---------------- desenho: cenario ---------------- */

static unsigned char biome_canopy(void)
{
#if VIDEO_RG6
    return COL_FG;
#else
    return (screen_attr[cur_screen][0] & 1) ? COL_BLUE : COL_RED;
#endif
}

static void draw_tree(int x, int y, int w, int h)
{
    unsigned char can = biome_canopy();
    lrect(x + w / 2 - 1, y + h - 4, 2, 4, COL_TRUNK);
    lrect(x, y + 2, w, h - 5, can);
    lrect(x + 2, y, w - 4, 3, can);
#if !VIDEO_RG6
    lrect(x + 2, y + 3, 2, 2, COL_YELLOW);
#endif
}

static void draw_rock(int x, int y, int w, int h)
{
    lrect(x, y + 3, w, h - 3, COL_ACC);
    lrect(x + 2, y, w - 4, 4, COL_ACC);
    lrect(x + 2, y + 4, 3, 2, COL_FG);
}

static void draw_flower(int x, int y, int type)
{
    /* forma por tipo (legivel tambem no RG6) e cor por efeito:
     * 0 paralisia vermelha, 1 inversao azul, 2 velocidade amarela,
     * 3 imunidade verde/branca */
    static const unsigned char fcol[4] = {
#if VIDEO_RG6
        COL_FG, COL_FG, COL_FG, COL_FG
#else
        COL_RED, COL_BLUE, COL_YELLOW, COL_GREEN
#endif
    };
    unsigned char c = fcol[type];
    lrect(x + 3, y + 5, 1, 5, VIDEO_RG6 ? COL_FG : COL_GREEN);
    if (type == 0) {                    /* cruz */
        lrect(x + 2, y, 3, 7, c);
        lrect(x, y + 2, 7, 3, c);
    } else if (type == 1) {             /* losango */
        lrect(x + 3, y, 1, 7, c);
        lrect(x + 1, y + 2, 5, 3, c);
        lrect(x, y + 3, 7, 1, c);
    } else if (type == 2) {             /* estrela */
        lrect(x, y, 2, 2, c);
        lrect(x + 5, y, 2, 2, c);
        lrect(x + 2, y + 2, 3, 3, c);
        lrect(x, y + 5, 2, 2, c);
        lrect(x + 5, y + 5, 2, 2, c);
    } else {                            /* anel */
        lrect(x + 1, y, 5, 2, c);
        lrect(x + 1, y + 5, 5, 2, c);
        lrect(x, y + 2, 2, 3, c);
        lrect(x + 5, y + 2, 2, 3, c);
    }
    lrect(x + 3, y + 3, 1, 1, COL_FG);
}

static void draw_piece(int x, int y, int idx)
{
    /* pedaco do amuleto: cunha dourada com a marca do quadrante */
    lrect(x + 1, y, 6, 2, COL_ITEM);
    lrect(x, y + 2, 8, 5, COL_ITEM);
    lrect(x + 2, y + 7, 4, 2, COL_ITEM);
    lrect(x + 2 + (idx & 1) * 3, y + 3 + (idx >> 1) * 2, 1, 1,
          VIDEO_RG6 ? COL_BG : COL_RED);
}

static int piece_here(void)
{
    int i;
    for (i = 0; i < 4; i++)
        if (!piece_taken[i] && piece_screen[i] == cur_screen)
            return i;
    return -1;
}
#define PIECE_X 60
#define PIECE_Y 58

static void draw_cave(void)
{
    /* boca da caverna do guardiao no alto da tela de saida */
    lrect(48, HUD_H, 32, 30, COL_ACC);
    lrect(52, HUD_H + 4, 24, 26, VIDEO_RG6 ? COL_BG : COL_BLUE);
    lrect(58, HUD_H + 8, 12, 22, 0);
#if !VIDEO_RG6
    lrect(50, HUD_H + 2, 3, 3, COL_YELLOW);
    lrect(75, HUD_H + 2, 3, 3, COL_YELLOW);
#endif
    if (amulet < 4) {
        /* guardiao: figura alta barrando a entrada */
        lrect(60, HUD_H + 10, 8, 6, COL_DAN);
        lrect(59, HUD_H + 16, 10, 12, COL_DAN);
        lrect(61, HUD_H + 12, 2, 2, COL_FG);
        lrect(66, HUD_H + 12, 2, 2, COL_FG);
        lrect(56, HUD_H + 18, 3, 8, COL_DAN);
        lrect(69, HUD_H + 18, 3, 8, COL_DAN);
    }
}

static void draw_border(void)
{
    unsigned char ex = exits_mask[cur_screen];
    unsigned char can = biome_canopy();
    int x, y;
    /* mata das bordas: faixa de copa com troncos, aberturas nas
     * passagens (desenho barato, reparado com frequencia) */
    if (ex & 1) {
        lrect(0, HUD_H, GAP_X0, WALL, can);
        lrect(GAP_X1, HUD_H, LW - GAP_X1, WALL, can);
    } else
        lrect(0, HUD_H, LW, WALL, can);
    if (ex & 4) {
        lrect(0, SCR_H - WALL, GAP_X0, WALL, can);
        lrect(GAP_X1, SCR_H - WALL, LW - GAP_X1, WALL, can);
    } else
        lrect(0, SCR_H - WALL, LW, WALL, can);
    if (ex & 8) {
        lrect(0, HUD_H, WALL, GAP_Y0 - HUD_H, can);
        lrect(0, GAP_Y1, WALL, SCR_H - GAP_Y1, can);
    } else
        lrect(0, HUD_H, WALL, SCR_H - HUD_H, can);
    if (ex & 2) {
        lrect(LW - WALL, HUD_H, WALL, GAP_Y0 - HUD_H, can);
        lrect(LW - WALL, GAP_Y1, WALL, SCR_H - GAP_Y1, can);
    } else
        lrect(LW - WALL, HUD_H, WALL, SCR_H - HUD_H, can);
    for (x = 2; x < LW; x += 16) {
        lrect(x, HUD_H + 2, 2, WALL - 3, COL_TRUNK);
        lrect(x, SCR_H - WALL + 1, 2, WALL - 3, COL_TRUNK);
    }
    for (y = HUD_H + 4; y < SCR_H - 6; y += 20) {
        lrect(2, y, 2, 4, COL_TRUNK);
        lrect(LW - WALL + 2, y, 2, 4, COL_TRUNK);
    }
#if !VIDEO_RG6
    for (x = 6; x < LW; x += 32) {
        lrect(x, HUD_H + 1, 2, 2, COL_YELLOW);
        lrect(x, SCR_H - WALL + 1, 2, 2, COL_YELLOW);
    }
#endif
}

static void draw_static(void)
{
    int i, p;
    /* textura do chao, deterministica por tela */
    for (i = 0; i < 12; i++) {
        int x = 10 + (int)((screen_attr[cur_screen][i & 7] * 13 +
                            i * 37) % 106);
        int y = HUD_H + 10 + (int)((screen_attr[(cur_screen + i * 17) & 255]
                                    [(i + 2) & 7] * 7 + i * 29) % 148);
        lrect(x, y, 2, 1, (i & 1) ? COL_ACC : COL_FG);
    }
    draw_border();
    for (i = 0; i < obs_n; i++) {
        if (obs_kind[i])
            draw_rock(obs_x[i], obs_y[i], obs_w[i], obs_h[i]);
        else
            draw_tree(obs_x[i], obs_y[i], obs_w[i], obs_h[i]);
    }
    if (flower_type >= 0)
        draw_flower(flower_x, flower_y, flower_type);
    p = piece_here();
    if (p >= 0)
        draw_piece(PIECE_X, PIECE_Y, p);
    if (cur_screen == exit_screen)
        draw_cave();
    need_static = 0;
}

static void draw_hud(void)
{
    int i;
    static const char eff_letter[5] = { '-', 'P', 'I', 'V', 'M' };
    char buf[2];
    lrect(0, 0, LW, HUD_H, VIDEO_RG6 ? COL_BG : COL_BLUE);
    ltext(2, 2, "PTS", COL_TEXT, 1);
    lnum(16, 2, score, 6, COL_FG);
    ltext(44, 2, "SELVA", COL_TEXT, 1);
    lnum(66, 2, level, 2, COL_FG);
    for (i = 0; i < lives && i < 6; i++)
        lrect(88 + i * 4, 2, 3, 5, COL_DAN);
    /* pedacos do amuleto */
    for (i = 0; i < 4; i++) {
        if (i < amulet)
            lrect(2 + i * 7, 9, 5, 5, COL_ITEM);
        else {
            lrect(2 + i * 7, 9, 5, 1, COL_TEXT);
            lrect(2 + i * 7, 13, 5, 1, COL_TEXT);
            lrect(2 + i * 7, 9, 1, 5, COL_TEXT);
            lrect(6 + i * 7, 9, 1, 5, COL_TEXT);
        }
    }
    ltext(34, 9, "EXPL", COL_TEXT, 1);
    lnum(52, 9, explored * 100 / NSCREEN, 3, COL_FG);
    ltext(66, 9, "%", COL_TEXT, 1);
    buf[0] = eff_letter[effect];
    buf[1] = 0;
    ltext(78, 9, "FLOR", COL_TEXT, 1);
    ltext(96, 9, buf, COL_DAN, 1);
    if (effect > 0)
        lrect(102, 10, effect_timer / 30 > 22 ? 22 : effect_timer / 30,
              3, COL_DAN);
    lrect(0, HUD_H - 1, LW, 1, COL_FG);
    hud_dirty = 0;
}

/* apaga caixa com o chao e marca reparo so se encostar em
 * elemento estatico (mata, obstaculo, flor, pedaco, caverna):
 * redesenhar o cenario inteiro a cada quadro derrubaria o ritmo */
static void erase_box(int x, int y, int w, int h)
{
    int i;
    if (y < HUD_H) {
        h -= HUD_H - y;
        y = HUD_H;
        if (h <= 0)
            return;
    }
    lrect(x, y, w, h, COL_BG);
    if (x < WALL + 2 || x + w > LW - WALL - 2 ||
        y < HUD_H + WALL + 2 || y + h > SCR_H - WALL - 2)
        need_static = 1;
    for (i = 0; i < obs_n; i++)
        if (overlap(x, y, w, h, obs_x[i] - 1, obs_y[i] - 1,
                    obs_w[i] + 2, obs_h[i] + 2))
            need_static = 1;
    if (flower_type >= 0 &&
        overlap(x, y, w, h, flower_x - 1, flower_y - 1, 9, 12))
        need_static = 1;
    if (piece_here() >= 0 &&
        overlap(x, y, w, h, PIECE_X - 1, PIECE_Y - 1, 10, 11))
        need_static = 1;
    if (cur_screen == exit_screen &&
        overlap(x, y, w, h, 47, HUD_H, 34, 32))
        need_static = 1;
}

/* ---------------- desenho: personagens ---------------- */

static void draw_player(int x, int y)
{
    int step = (frame_no >> 2) & 1;
    if (invuln > 0 && (frame_no & 2) && game_state == 1)
        return;                         /* piscando ao renascer */
    /* chapeu */
    lrect(x, y + 1, 10, 2, COL_DAN);
    lrect(x + 3, y - 1, 5, 2, COL_DAN);
    /* cabeca e tronco */
    lrect(x + 3, y + 3, 4, 3, COL_FG);
    lrect(x + 2, y + 6, 6, 4, COL_FG);
    lrect(x + 2, y + 9, 6, 1, COL_DAN);
    /* pernas alternando */
    if (step) {
        lrect(x + 2, y + 10, 2, 4, COL_ACC);
        lrect(x + 6, y + 10, 2, 3, COL_ACC);
    } else {
        lrect(x + 2, y + 10, 2, 3, COL_ACC);
        lrect(x + 6, y + 10, 2, 4, COL_ACC);
    }
    /* espada na mao conforme o rumo */
    if (swing_timer <= 0) {
        if (facing == 1)
            lrect(x + 8, y + 7, 4, 1, COL_TEXT);
        else if (facing == 3)
            lrect(x - 2, y + 7, 4, 1, COL_TEXT);
    }
}

static void sword_box(int *bx, int *by, int *bw, int *bh)
{
    if (swing_dir == 0)      { *bx = player_x + 1; *by = player_y - 10; *bw = 6; *bh = 10; }
    else if (swing_dir == 2) { *bx = player_x + 1; *by = player_y + PL_H; *bw = 6; *bh = 10; }
    else if (swing_dir == 1) { *bx = player_x + PL_W; *by = player_y + 1; *bw = 11; *bh = 10; }
    else                     { *bx = player_x - 11; *by = player_y + 1; *bw = 11; *bh = 10; }
}

static void draw_sword(void)
{
    int bx, by, bw, bh;
    sword_box(&bx, &by, &bw, &bh);
    if (swing_dir == 0 || swing_dir == 2) {
        lrect(bx + 2, by, 2, bh, COL_TEXT);
        lrect(bx, swing_dir == 0 ? by + bh - 2 : by, bw, 1, COL_DAN);
    } else {
        lrect(bx, by + 4, bw, 2, COL_TEXT);
        lrect(swing_dir == 1 ? bx : bx + bw - 1, by + 2, 1, 6, COL_DAN);
    }
    prev_sword_x = bx;
    prev_sword_y = by;
    sword_drawn = 1;
}

static void draw_enemy(struct enemy *e)
{
    int x = e->px, y = e->py;
    int ph = (frame_no >> 2) & 1;
    switch (e->type) {
    case 0:                             /* cobra */
        lrect(x, y + 5, 10, 3, COL_DAN);
        lrect(x + (ph ? 7 : 1), y + 2, 3, 3, COL_DAN);
        lrect(x + (ph ? 9 : 1), y + 3, 1, 1, COL_FG);
        break;
    case 1:                             /* aranha */
        lrect(x + 2, y + 2, 6, 5, COL_ACC);
        lrect(x, y, 2, 2, COL_ACC);
        lrect(x + 8, y, 2, 2, COL_ACC);
        lrect(x, y + 6, 2, 2, COL_ACC);
        lrect(x + 8, y + 6, 2, 2, COL_ACC);
        lrect(x + 4, y + 3, 2, 2, COL_DAN);
        break;
    case 2:                             /* nativo */
        lrect(x + 3, y, 4, 3, COL_DAN);
        lrect(x + 2, y + 3, 6, 4, COL_DAN);
        lrect(x + 2, y + (ph ? 7 : 6), 2, 2, COL_DAN);
        lrect(x + 6, y + (ph ? 6 : 7), 2, 2, COL_DAN);
        lrect(x + 8, y + 1, 1, 6, COL_FG);   /* lanca */
        break;
    case 3:                             /* hipopotamo invulneravel */
        lrect(x, y + 2, 10, 6, COL_ACC);
        lrect(x + (e->dir == 3 ? 0 : 7), y, 3, 3, COL_ACC);
        lrect(x + (e->dir == 3 ? 1 : 8), y + 1, 1, 1, COL_FG);
        lrect(x + 1, y + 8, 2, 1, COL_ACC);
        lrect(x + 7, y + 8, 2, 1, COL_ACC);
        break;
    case 4:                             /* morcego */
        lrect(x + 3, y + 3, 4, 4, COL_DAN);
        lrect(x, y + (ph ? 1 : 4), 3, 2, COL_DAN);
        lrect(x + 7, y + (ph ? 1 : 4), 3, 2, COL_DAN);
        break;
    default:                            /* escorpiao */
        lrect(x + 1, y + 4, 8, 3, COL_ITEM);
        lrect(x + 8, y + 1, 2, 4, COL_ITEM);
        lrect(x, y + 2, 2, 2, COL_ITEM);
        lrect(x + 2, y + 7, 2, 1, COL_ITEM);
        lrect(x + 6, y + 7, 2, 1, COL_ITEM);
        break;
    }
    e->drawn = 1;
}

static void render(void)
{
    int i;
    if (sword_drawn) {
        erase_box(prev_sword_x - 1, prev_sword_y - 1, 14, 14);
        sword_drawn = 0;
    }
    if (pl_drawn && (prev_pl_x != player_x || prev_pl_y != player_y ||
                     (frame_no & 3) == 0)) {
        erase_box(prev_pl_x - 3, prev_pl_y - 3, PL_W + 6, PL_H + 6);
        pl_drawn = 0;
    }
    for (i = 0; i < MAX_ENEMY; i++) {
        if (enemies[i].drawn &&
            (enemies[i].px != (enemies[i].x >> 4) ||
             enemies[i].py != (enemies[i].y >> 4) ||
             !enemies[i].active || (frame_no & 3) == 0)) {
            erase_box(enemies[i].px - 1, enemies[i].py - 1, 12, 11);
            enemies[i].drawn = 0;
        }
    }
    if (need_static)
        draw_static();
    for (i = 0; i < MAX_ENEMY; i++) {
        if (!enemies[i].active || enemies[i].drawn)
            continue;
        enemies[i].px = enemies[i].x >> 4;
        enemies[i].py = enemies[i].y >> 4;
        draw_enemy(&enemies[i]);
    }
    if (game_state == 1 || game_state == 6) {
        if (!pl_drawn) {
            draw_player(player_x, player_y);
            prev_pl_x = player_x;
            prev_pl_y = player_y;
            pl_drawn = 1;
        }
        if (swing_timer > 0)
            draw_sword();
    }
    if (hud_dirty)
        draw_hud();
}

/* ---------------- troca de tela ---------------- */

static void load_screen(int scr, int px, int py)
{
    cur_screen = scr;
    dbg_exits = exits_mask[scr];
    if (!(visited[scr >> 3] & (1 << (scr & 7)))) {
        visited[scr >> 3] |= (unsigned char)(1 << (scr & 7));
        explored++;
        add_score(10);                  /* tela nova explorada */
    }
    compute_flower(scr);
    compute_obstacles(scr);
    pl_fx = px << 4;
    pl_fy = py << 4;
    player_x = px;
    player_y = py;
    entry_x = px;
    entry_y = py;
    swing_timer = 0;
    pl_drawn = 0;
    sword_drawn = 0;
    spawn_enemies(scr);
    count_enemies();
    clear_screen();
    draw_hud();
    draw_static();
    render();
}

static void start_death(void)
{
    game_state = 4;
    state_timer = 30;
    sfx_start(5);
    erase_box(player_x - 3, player_y - 3, PL_W + 6, PL_H + 6);
    pl_drawn = 0;
    lrect(player_x, player_y + 4, PL_W, 3, COL_DAN);
    lrect(player_x + 2, player_y + 2, 4, 7, COL_DAN);
}

static void win_jungle(void)
{
    game_state = 6;
    state_timer = 0;
    add_score(1000 + lives * 100);
    sfx_start(7);
}

/* ---------------- passo de jogo ---------------- */

static void update_step(int input)
{
    int dx = 0, dy = 0, sp, nx, ny, i, p;
    if (game_state == 4) {              /* morrendo */
        if (--state_timer <= 0) {
            lives--;
            hud_dirty = 1;
            if (lives <= 0) {
                game_state = 5;
            } else {
                effect = 0;
                effect_timer = 0;
                invuln = 90;
                load_screen(cur_screen, entry_x, entry_y);
                game_state = 1;
            }
        }
        return;
    }
    if (game_state != 1)
        return;
    if (screen_dirty) {                 /* gancho do smoke test */
        int scr = screen_dirty - 1;
        screen_dirty = 0;
        if (scr >= 0 && scr < NSCREEN)
            load_screen(scr, 60, 100);
        return;
    }
    if (invuln > 0)
        invuln--;
    if (effect_timer > 0 && --effect_timer == 0) {
        effect = 0;
        hud_dirty = 1;
    }
    if ((frame_no & 7) == 0 && effect > 0)
        hud_dirty = 1;                  /* barra do efeito */

    /* rumo pedido (flor de inversao troca os sentidos) */
    if (input & MOVE_LEFT)  dx = -1;
    if (input & MOVE_RIGHT) dx = 1;
    if (input & MOVE_UP)    dy = -1;
    if (input & MOVE_DOWN)  dy = 1;
    if (effect == 2) {
        dx = -dx;
        dy = -dy;
    }
    if (effect == 1) {                  /* paralisia: nao anda */
        dx = 0;
        dy = 0;
    }
    if (dx > 0) facing = 1;
    else if (dx < 0) facing = 3;
    else if (dy < 0) facing = 0;
    else if (dy > 0) facing = 2;

    sp = effect == 3 ? 44 : 30;         /* 1/16 px por passo */
    if (dx && dy)
        sp = sp * 3 / 4;               /* diagonal sem ganhar velocidade */
    nx = pl_fx + dx * sp;
    if (!blocked_at(nx >> 4, player_y, PL_W, PL_H))
        pl_fx = nx;
    ny = pl_fy + dy * sp;
    if (!blocked_at(player_x, ny >> 4, PL_W, PL_H))
        pl_fy = ny;
    player_x = pl_fx >> 4;
    player_y = pl_fy >> 4;

    /* atravessou uma abertura: tela vizinha da grade 16x16 */
    if (player_x < 0 && (exits_mask[cur_screen] & 8)) {
        load_screen(cur_screen - 1, LW - WALL - PL_W - 2, player_y);
        return;
    }
    if (player_x + PL_W > LW && (exits_mask[cur_screen] & 2)) {
        load_screen(cur_screen + 1, WALL + 2, player_y);
        return;
    }
    if (player_y < HUD_H && (exits_mask[cur_screen] & 1)) {
        load_screen(cur_screen - 16, player_x, SCR_H - WALL - PL_H - 2);
        return;
    }
    if (player_y + PL_H > SCR_H && (exits_mask[cur_screen] & 4)) {
        load_screen(cur_screen + 16, player_x, HUD_H + WALL + 2);
        return;
    }
    /* sem passagem naquele rumo, a mata segura o explorador */
    if (player_x < WALL - 2 && !(exits_mask[cur_screen] & 8)) {
        pl_fx = (WALL - 2) << 4;
        player_x = WALL - 2;
    }
    if (player_x > LW - WALL - PL_W + 2 &&
        !(exits_mask[cur_screen] & 2)) {
        pl_fx = (LW - WALL - PL_W + 2) << 4;
        player_x = LW - WALL - PL_W + 2;
    }
    if (player_y < HUD_H + WALL - 2 &&
        !(exits_mask[cur_screen] & 1)) {
        pl_fy = (HUD_H + WALL - 2) << 4;
        player_y = HUD_H + WALL - 2;
    }
    if (player_y > SCR_H - WALL - PL_H + 2 &&
        !(exits_mask[cur_screen] & 4)) {
        pl_fy = (SCR_H - WALL - PL_H + 2) << 4;
        player_y = SCR_H - WALL - PL_H + 2;
    }

    /* caverna do guardiao: com o amuleto completo, sai da selva */
    if (cur_screen == exit_screen && amulet >= 4 &&
        overlap(player_x, player_y, PL_W, PL_H, 58, HUD_H + 6, 12, 24)) {
        win_jungle();
        return;
    }

    /* pedaco do amuleto */
    p = piece_here();
    if (p >= 0 && overlap(player_x, player_y, PL_W, PL_H,
                          PIECE_X, PIECE_Y, 8, 9)) {
        piece_taken[p] = 1;
        amulet++;
        add_score(500);
        sfx_start(3);
        need_static = 1;
        hud_dirty = 1;
    }

    /* flor de efeito */
    if (flower_type >= 0 &&
        overlap(player_x, player_y, PL_W, PL_H,
                flower_x, flower_y, 7, 10)) {
        effect = flower_type + 1;
        effect_timer = effect == 1 ? 150 : 450;
        flower_taken[cur_screen >> 3] |=
            (unsigned char)(1 << (cur_screen & 7));
        flower_type = -1;
        add_score(50);
        sfx_start(effect == 3 || effect == 4 ? 6 : 3);
        need_static = 1;
        hud_dirty = 1;
    }

    /* espada */
    if (swing_timer > 0)
        swing_timer--;
    if ((input & MOVE_FIRE) && !(prev_input & MOVE_FIRE) &&
        swing_timer <= 0) {
        int bx, by, bw, bh;
        swing_timer = 9;
        swing_dir = facing;
        swings++;
        sfx_start(1);
        sword_box(&bx, &by, &bw, &bh);
        for (i = 0; i < MAX_ENEMY; i++) {
            struct enemy *e = &enemies[i];
            if (!e->active || e->type == 3)
                continue;               /* hipopotamo e invulneravel */
            if (overlap(bx, by, bw, bh, e->x >> 4, e->y >> 4, 10, 8)) {
                e->active = 0;
                kills++;
                add_score(100);
                sfx_start(2);
                erase_box(e->px - 1, e->py - 1, 12, 11);
                e->drawn = 0;
            }
        }
        count_enemies();
    }
    prev_input = input;

    update_enemies();

    /* contato mortal (flor de imunidade e renascimento protegem) */
    if (invuln <= 0 && effect != 4) {
        for (i = 0; i < MAX_ENEMY; i++) {
            struct enemy *e = &enemies[i];
            if (!e->active)
                continue;
            if (overlap(player_x + 1, player_y + 1, PL_W - 2, PL_H - 2,
                        (e->x >> 4) + 1, (e->y >> 4) + 1, 8, 6)) {
                start_death();
                return;
            }
        }
    }
}

/* ---------------- partida, titulo e telas ---------------- */

static void setup_game(void)
{
    score = 0;
    lives = 4;
    level = 1;
    kills = 0;
    swings = 0;
    next_extra = 5000;
    effect = 0;
    effect_timer = 0;
    invuln = 150;
    facing = 1;
    prev_input = 0xFFFF;
    screen_dirty = 0;
    gen_jungle();
    game_state = 1;
    load_screen(start_screen, 60, 100);
    mirror_score();
}

static void next_jungle(void)
{
    level++;
    effect = 0;
    effect_timer = 0;
    invuln = 90;
    gen_jungle();
    game_state = 1;
    load_screen(start_screen, 60, 100);
}

static void play_game(void)
{
    unsigned int last_ticks;
    setup_game();
    last_ticks = ticks;
    while (game_state != 5) {
        int input, dt, step;
        unsigned int now = ticks;
        dt = (int)((now - last_ticks) / 12U);
        last_ticks = now;
        if (dt < 1) dt = 1;
        if (dt > 3) dt = 3;
        frame_no++;
        input = read_input();
        for (step = 0; step < dt; step++)
            update_step(input);
        if (game_state == 6)
            break;
        render();
        sfx_tick(dt, 0);
        frame_wait();
    }
}

/* espera fogo (borda) com prompt piscando; quem chamou decide o
 * modo de controle pelos globais input_fire_joy/key */
static void wait_fire(int y, const char *prompt)
{
    int input, prev = 0xFFFF;
    for (;;) {
        input = read_input();
        if ((input & MOVE_FIRE) && !(prev & MOVE_FIRE))
            return;
        prev = input;
        frame_wait();
        frame_no++;
        sfx_tick(1, 0);
        if ((frame_no & 15) == 0) {
            lrect(0, y, LW, 7, COL_BG);
            if ((frame_no >> 4) & 1)
                ltext_c(y, prompt, COL_FG, 1);
        }
    }
}

static void draw_title_jungle(void)
{
    int x, y;
    lrect(0, SCR_H - 12, LW, 12, COL_CANOPY);
    lrect(0, 0, WALL, SCR_H, COL_CANOPY);
    lrect(LW - WALL, 0, WALL, SCR_H, COL_CANOPY);
    for (x = 4; x < LW; x += 16)
        lrect(x, SCR_H - 9, 2, 6, COL_TRUNK);
    for (y = 6; y < SCR_H - 16; y += 20) {
        lrect(2, y, 2, 5, COL_TRUNK);
        lrect(LW - WALL + 2, y, 2, 5, COL_TRUNK);
    }
    cur_screen = start_screen;
}

static void draw_title(void)
{
    int i;
    game_state = 0;
    level = 1;
    lives = 4;
    amulet = 0;
    explored = 0;
    effect = 0;
    invuln = 0;
    facing = 1;
    swing_timer = 0;
    clear_screen();
    draw_title_jungle();
    ltext_c(6, "SABRE", COL_FG, TITLE_SCALE);
    ltext_c(8 + 6 * TITLE_SCALE, "WULF", COL_DAN, TITLE_SCALE);
    ltext_c(12 + 12 * TITLE_SCALE, "MC-1000", COL_ACC, 2);
    for (i = 0; i < 4; i++)
        draw_piece(40 + i * 14, 66, i);
    player_x = 59;
    player_y = 82;
    draw_player(59, 82);
    {
        struct enemy demo;
        demo.active = 1; demo.drawn = 0; demo.x = 0; demo.y = 0;
        demo.t = 0; demo.type = 0; demo.dir = 1;
        demo.px = 30; demo.py = 86;
        draw_enemy(&demo);
        demo.type = 3; demo.dir = 3; demo.px = 88;
        draw_enemy(&demo);
    }
    ltext_c(104, "ACHE OS 4 PEDACOS", COL_TEXT, 1);
    ltext_c(112, "DO AMULETO E ENTRE NA", COL_TEXT, 1);
    ltext_c(120, "CAVERNA DO GUARDIAO", COL_TEXT, 1);
    ltext_c(130, "O/P/Q/A ANDA - M ESPADA", COL_TEXT, 1);
    ltext_c(140, "REQUER ROM B + PL48 48KB", COL_DAN, 1);
    ltext_c(164, "DR MARCELO COELHO SILVA", COL_ACC, 1);
}

/* segunda pagina do titulo: legenda das flores e dos bichos */
static void draw_help(void)
{
    int i;
    static const char *flower_name[4] = {
        "FLOR CRUZ PARALISA", "FLOR LOSANGO INVERTE",
        "FLOR ESTRELA ACELERA", "FLOR ANEL IMUNIZA"
    };
    static const char *beast_name[6] = {
        "COBRA", "ARANHA", "NATIVO",
        "HIPOPOTAMO NAO MORRE", "MORCEGO", "ESCORPIAO"
    };
    clear_screen();
    ltext_c(8, "FLORES DA SELVA", COL_FG, 2);
    for (i = 0; i < 4; i++) {
        draw_flower(18, 28 + i * 16, i);
        ltext(32, 30 + i * 16, flower_name[i], COL_TEXT, 1);
    }
    ltext_c(96, "BICHOS", COL_FG, 2);
    for (i = 0; i < 6; i++) {
        struct enemy e;
        e.active = 1;
        e.type = (char)i;
        e.drawn = 0;
        e.dir = 1;
        e.x = 0;
        e.y = 0;
        e.px = 18;
        e.py = 112 + i * 11;
        e.t = 0;
        draw_enemy(&e);
        ltext(34, 113 + i * 11, beast_name[i], COL_TEXT, 1);
    }
    ltext_c(182, "SELVA DE 256 TELAS", COL_ACC, 1);
}

static void title_screen(void)
{
    int page = 0, input, prev = 0xFFFF, t = 0;
    draw_title();
    for (;;) {
        input = read_input();
        if ((input & MOVE_FIRE) && !(prev & MOVE_FIRE))
            break;
        prev = input;
        frame_wait();
        frame_no++;
        sfx_tick(1, 0);
        if (++t > 420) {                /* alterna titulo e legenda */
            t = 0;
            page = !page;
            if (page)
                draw_help();
            else
                draw_title();
        }
        if ((frame_no & 15) == 0 && !page) {
            lrect(10, 152, LW - 20, 7, COL_BG);
            if ((frame_no >> 4) & 1)
                ltext_c(152, "M TECLADO - FOGO JOYSTICK", COL_FG, 1);
        }
    }
    control_joystick_mode = input_fire_joy && !input_fire_key;
    rng_state ^= (unsigned int)ticks;
    sound_off();
}

static void panel(int y, int h)
{
    lrect(14, y, LW - 28, h, VIDEO_RG6 ? COL_BG : COL_BLUE);
    lrect(14, y, LW - 28, 1, COL_FG);
    lrect(14, y + h - 1, LW - 28, 1, COL_FG);
}

static void game_over_screen(void)
{
    sfx_start(5);
    panel(48, 84);
    ltext_c(56, "FIM DE JOGO", COL_FG, 2);
    ltext(30, 76, "PONTOS", COL_TEXT, 1);
    lnum(58, 76, score, 6, COL_FG);
    ltext(30, 86, "RECORDE", COL_TEXT, 1);
    lnum(62, 86, hi_score, 6, COL_FG);
    ltext(30, 96, "EXPLORADO", COL_TEXT, 1);
    lnum(70, 96, explored * 100 / NSCREEN, 3, COL_FG);
    ltext(84, 96, "%", COL_TEXT, 1);
    if (score >= hi_score && score > 0)
        ltext_c(106, "NOVO RECORDE!", COL_DAN, 1);
    wait_fire(118, "FOGO VOLTA");
}

static void win_screen(void)
{
    int i;
    panel(40, 96);
    ltext_c(48, "SAIU DA SELVA!", COL_FG, 2);
    for (i = 0; i < 4; i++)
        draw_piece(40 + i * 14, 66, i);
    ltext(30, 84, "PONTOS", COL_TEXT, 1);
    lnum(58, 84, score, 6, COL_FG);
    ltext(30, 94, "EXPLORADO", COL_TEXT, 1);
    lnum(70, 94, explored * 100 / NSCREEN, 3, COL_FG);
    ltext(84, 94, "%", COL_TEXT, 1);
    ltext_c(106, "OUTRA SELVA ESPERA", COL_TEXT, 1);
    wait_fire(120, "FOGO CONTINUA");
}

/* ---------------- modo de jogo e partida ---------------- */

#define MC_PLAY    ((volatile unsigned char *)0x0104)
#define MC_PLAYMX  ((volatile unsigned char *)0x0105)
#define MC_HEAD    ((volatile unsigned char *)0x0106)
#define MC_RCRDPT  ((volatile unsigned int *)0x0109)
#define MC_RECORD  ((volatile unsigned char *)0x010B)
#define MC_KEY0    ((volatile unsigned char *)0x011B)
#define MC_JOB     ((volatile unsigned char *)0x0120)
#define MC_SCOREA  ((volatile unsigned char *)0x0123)
#define MC_SCOREB  ((volatile unsigned char *)0x0124)
#define MC_SHAPE0  ((volatile unsigned char *)0x0125)
#define MC_JOBM    ((volatile unsigned char *)0x0130)
#define MC_DSNAM   ((volatile unsigned int *)0x0163)
#define MC_DENAM   ((volatile unsigned int *)0x0165)

static void gaming_mode_init(void)
{
    volatile unsigned char *page = (volatile unsigned char *)0x0100;
    memset((void *)page, 0xFF, 256); /* musica/shape desligados */
    *MC_PLAY = 0x01;
    *MC_PLAYMX = 0x01;
    *MC_HEAD = 0x00;
    *MC_RCRDPT = 0x010B;
    memset((void *)MC_RECORD, 0, 16);
    memset((void *)MC_KEY0, 0xFF, 4);
    *MC_JOB = 0xC9;                 /* RET */
    *MC_SCOREA = 0;
    *MC_SCOREB = 0;
    *MC_SHAPE0 = 0xFF;
    *MC_JOBM = 0xC9;                /* RET */
    page[0x39] = 0;
    page[0x42] = 0;
    page[0x4B] = 0;
    page[0x5E] = 0;
    *MC_DSNAM = 0x8000;
    *MC_DENAM = 0x8200;
}

int main(void)
{
    hi_score = 0;
    rng_state = 0xACE1;
    start_screen = 8 * 16 + 8;
    cur_screen = start_screen;
    __asm__("\tdi\n");
    gaming_mode_init();
    z80_outp(0x80, VIDEO_PORT);     /* CG6 0x98 ou RG6 0x9E */
    ay_init();
    *(unsigned char *)0x0038 = 0xC3;
    *(unsigned int *)0x0039 = (unsigned int)tick_isr;
    ticks = 0;
    next_frame = 0;
    __asm__("\tei\n");
    for (;;) {
        title_screen();
        play_game();
        while (game_state == 6) {       /* venceu: selva seguinte */
            if (score > hi_score)
                hi_score = score;
            mirror_score();
            sound_off();
            win_screen();
            next_jungle();
            /* continua a partida sem zerar pontos/vidas */
            {
                unsigned int last_ticks = ticks;
                while (game_state != 5 && game_state != 6) {
                    int input, dt, step;
                    unsigned int now = ticks;
                    dt = (int)((now - last_ticks) / 12U);
                    last_ticks = now;
                    if (dt < 1) dt = 1;
                    if (dt > 3) dt = 3;
                    frame_no++;
                    input = read_input();
                    for (step = 0; step < dt; step++)
                        update_step(input);
                    if (game_state == 6)
                        break;
                    render();
                    sfx_tick(dt, 0);
                    frame_wait();
                }
            }
        }
        if (score > hi_score)
            hi_score = score;
        mirror_score();
        sound_off();
        game_over_screen();
    }
    return 0;
}
