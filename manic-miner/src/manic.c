/*
 * MANIC MINER MC-1000 - conversao homebrew para o CCE MC-1000
 * ------------------------------------------------------------
 * REQUER ROM B + PL48 (48 KB): nao roda no MC-1000 de fabrica
 * (16 KB) nem so com a ROM A. O binario passa de 16 KB (as 20
 * cavernas moram na RAM da PL48, $4000-$BFFF; a pilha fica no
 * topo da PL48, $BFF0) e fica abaixo da janela de VRAM ($8000).
 *
 * Recriacao ORIGINAL, escrita do zero em C (z88dk, alvo +mc1000),
 * das regras classicas do Manic Miner (ZX Spectrum 48 KB, 1983):
 * Willy atravessa 20 cavernas nomeadas recolhendo 5 itens por
 * caverna para abrir a saida, antes de o ar acabar, evitando
 * guardioes em patrulha, espinhos, esteiras, pisos que
 * desmoronam e plataformas moveis, com vidas e placar. Nenhum
 * codigo, mapa, desenho ou som do original foi copiado e nenhuma
 * ROM foi usada: layouts, sprites e sons sao proprios, feitos a
 * partir dos nomes/temas publicos das cavernas.
 * Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.
 *
 * Conjunto "Spectrum 48k - MC 1000". Motor no padrao do Jetpac
 * MC-1000: desenho incremental (apaga redesenhando os ladrilhos
 * sob os sprites), leitura direta da matriz pelo AY-3-8910, IRQ
 * propria de 368 Hz so contando ticks, modo de jogo inicializado
 * (pagina 0x0100-0x01FF, placar espelhado, IRQ da ROM nao
 * encadeada). DUAS versoes de video da mesma fonte:
 *  - RG6/HGR (fiel): 256x192, 2 cores, porta 0x80 = 0x9E.
 *  - CG6 (colorida): 128x192, 4 cores, porta 0x80 = 0x98
 *    (CSS=0 verde/amarelo/azul/vermelho); fundo azul, Willy
 *    amarelo, plataformas/guardioes alternando verde/vermelho
 *    por caverna, itens piscando - a cor separa perigo e premio.
 * Coordenadas logicas de 256 px nas duas versoes (CG6 desenha
 * com metade da largura); ladrilhos de 8x8 logicos, grade 32x16.
 *
 * Controles: O/P esquerda/direita, M (ou espaco) pula; ou
 * joystick 1 (direcoes + fogo/cima pula). Quem comeca escolhe o
 * modo (M = teclado, fogo = joystick); nao misturar no meio.
 * Pulo com trajetoria comprometida, como no classico: a direcao
 * e escolhida na decolagem. Plataformas sao atravessaveis por
 * baixo (adaptacao declarada); paredes sao solidas.
 */

#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <arch/z80.h>
#include "caverns.h"

#ifndef VIDEO_RG6
#define VIDEO_RG6 1
#endif

#define MOVE_RIGHT 1
#define MOVE_LEFT  2
#define MOVE_JUMP  4
#define MOVE_FIRE  16

#if VIDEO_RG6
#define SCR_W       256
#define VIDEO_PORT  0x9E
#define COL_BG      0
#define COL_FG      1
#define COL_ACC     1
#define COL_DAN     1
#define COL_TEXT    1
#define TITLE_SCALE 4
#else
#define SCR_W       128
#define VIDEO_PORT  0x98
#define COL_GREEN   0
#define COL_YELLOW  1
#define COL_BLUE    2
#define COL_RED     3
#define COL_BG      COL_BLUE
#define COL_FG      COL_YELLOW
#define COL_ACC     COL_GREEN
#define COL_DAN     COL_RED
#define COL_TEXT    COL_YELLOW
#define TITLE_SCALE 2
#endif

#define SCR_H    192
#define PLAY_Y   24             /* topo da grade 32x16 de 8x8 */
#define TILE     8
#define WILLY_W  8
#define WILLY_H  14
#define EN_W     8
#define EN_H     12
#define MAX_EN   5

static int iabs(int v) { return v < 0 ? -v : v; }

/* retangulo em coordenadas logicas (256 de largura nas duas
 * versoes; no CG6 a largura cai pela metade) */
static void rect_fill(int x, int y, int w, int h, unsigned char c);
static void rect_l(int x, int y, int w, int h, unsigned char c)
{
#if VIDEO_RG6
    rect_fill(x, y, w, h, c);
#else
    int x2 = (x + w) / 2;
    x = x / 2;
    w = x2 - x;
    if (w < 1) w = 1;
    rect_fill(x, y, w, h, c);
#endif
}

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

static void clear_screen(void)
{
#if VIDEO_RG6
    memset((void *)0x8000, 0x00, 6144);
#else
    memset((void *)0x8000, 0xAA, 6144);         /* azul */
#endif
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
    {'/',0x12A4}, {'\'',0x2400},
    {0,0}
};

static void draw_text(int x, int y, const char *s, unsigned char c,
                      int scale)
{
    int r, col, start;
    const struct glyph *g;
    for (; *s; s++) {
        char ch = *s;
        int gi;
        if (ch >= '0' && ch <= '9') gi = ch - '0' + 1;
        else if (ch >= 'A' && ch <= 'Z') gi = ch - 'A' + 11;
        else if (ch == '+') gi = 37;
        else if (ch == '-') gi = 38;
        else if (ch == '.') gi = 39;
        else if (ch == '!') gi = 40;
        else if (ch == ':') gi = 41;
        else if (ch == '/') gi = 42;
        else if (ch == '\'') gi = 43;
        else gi = 0;
        g = font + gi;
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



/* ---------------- som (AY-3-8910) ----------------
 * Canal A: efeitos proprios. Mixer 0x5C: IOA saida, IOB entrada.
 * A varredura da matriz reescreve este valor no reg7.
 * kind: 1 pulo 3 item 4 saida 5 morte 6 vida extra 7 aviso de ar */
#define AY_MIXER 0x5C
static int sfx_frames, sfx_kind;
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
static void sound_off(void)
{
    ay_tone(0, 0, 0);
    ay_tone(1, 0, 0);
    ay_write(6, 16);
    ay_write(10, 0);
    sfx_frames = 0;
}
static void ay_init(void)
{
    ay_write(7, AY_MIXER);
    ay_tone(2, 0, 0);
    sound_off();
}
static const unsigned char sfx_len[8] = { 0,7,16,8,14,36,48,6 };
static const int sfx_base[8] = { 0,720,228,78,95,716,0,190 };
static const signed char sfx_slope[8] = { 0,-90,12,14,0,-16,0,0 };
static const unsigned char sfx_vol[8] = { 0,9,8,10,10,12,11,8 };
static void sfx_start(int kind)
{
    sfx_kind = kind;
    sfx_frames = sfx_len[kind];
}
static void sfx_tick(int dt, int noise_vol)
{
    (void)noise_vol;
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
}



/* ---------------- entrada: matriz direta pelo AY ----------------
 * Y1 (0xFD): cima=02 baixo=04 esq=08 dir=10 fogo=20 (joystick 1)
 * Y0 (0xFE): P=04   Y5 (0xDF): M=02   Y7 (0x7F): O=02
 * Y4 (0xEF): espaco=08
 * No titulo, M/espaco e fogo valem como FIRE (quem comeca
 * escolhe o modo); na partida vale so o modo escolhido. */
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
static int input_fire_joy, input_fire_key;
static int read_input(void)
{
    int input = 0;
    unsigned char y1 = scan_line(0xFD);
    input_fire_joy = (y1 & 0x20) != 0;
    input_fire_key = 0;
    if (scan_line(0xDF) & 0x02) input_fire_key = 1;   /* M */
    if (scan_line(0xEF) & 0x08) input_fire_key = 1;   /* espaco */
    if (input_fire_joy || input_fire_key)
        input |= MOVE_FIRE;
    if (control_joystick_mode) {
        if (y1 & 0x08) input |= MOVE_LEFT;
        if (y1 & 0x10) input |= MOVE_RIGHT;
        if (y1 & 0x02) input |= MOVE_JUMP;            /* cima pula */
        if (input_fire_joy) input |= MOVE_JUMP;       /* fogo pula */
    } else {
        if (scan_line(0x7F) & 0x02) input |= MOVE_LEFT;   /* O */
        if (scan_line(0xFE) & 0x04) input |= MOVE_RIGHT;  /* P */
        if (input_fire_key) input |= MOVE_JUMP;           /* M pula */
    }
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


/* ---------------- estado do jogo ----------------
 * game_state: 0 titulo, 1 jogando, 2 morrendo, 3 caverna
 * completa (bonus), 4 fim de jogo, 5 vitoria (20 cavernas). */

int score, hi_score, lives, cavern, items_left, air;
int game_state, deaths, completed;
int willy_x, willy_y;           /* pixel logico (smoke) */
int willy_fy;                   /* y em ponto fixo 1/16 (smoke) */
int dbg_exit_x, dbg_exit_y;     /* saida em pixel (smoke) */
int dbg_enemy_x, dbg_enemy_y;   /* 1o guardiao (smoke) */
int dbg_mover_x, dbg_mover_y;   /* plataforma movel (smoke) */
int crumble_gone, conveyor_pushes, on_mover, jumps, invuln;
static int vy, vx, facing, grounded, walk_frame;
static int fall_from, air_timer, state_timer, frame_no;
static int hud_dirty, air_dirty, next_extra, bonus;
static unsigned int rng_state;
static char grid[512];  /* 16 fileiras x 32 */
static int collected_xy[5][2], collected_n;
static int plat_col, wall_col, static_draw, item_kind;
static int item_xy[5][2], conv_xy[16][2], conv_n;

struct enemy { int active, axis, fx, fy, lo, hi, dir, px, py, dpx, dpy, drawn, kind, dphase; };
static struct enemy enemies[MAX_EN];
static int mover_active, mover_axis, mover_x, mover_y;
static int mover_x0, mover_y0, mover_x1, mover_y1, mover_dir;
static int mover_px, mover_py, mover_drawn, mover_dx, mover_dy;
static int willy_px, willy_py, willy_drawn, willy_dleg, willy_dfacing;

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
        score = 30000;
    hud_dirty = 1;
    mirror_score();
    if (score >= next_extra) {
        next_extra += 10000;
        lives++;
        sfx_start(6);
    }
}

static int is_floor(char c)
{
    if (c == '#') return 1;
    if (c == 'c') return 1;
    if (c == 'd') return 1;
    if (c == '<') return 1;
    if (c == '>') return 1;
    if (c == 'W') return 1;
    return 0;
}

static char tile_at(int col, int row)
{
    if (col < 0 || col > 31 || row < 0 || row > 15)
        return 'W';
    return grid[(row << 5) + col];
}

/* ---------------- desenho de ladrilhos ---------------- */

static void draw_tile(int col, int row)
{
    int x = col << 3, y = PLAY_Y + (row << 3);
    char c = tile_at(col, row);
    if (!static_draw)
        rect_l(x, y, TILE, TILE, COL_BG);
    if (c == '.') {
        /* decoracao de fundo deterministica por caverna */
        if (((col * 7 + row * 13 + cavern * 5) & 15) == 0)
            rect_l(x + 3, y + 3, 2, 2, plat_col);
        return;
    }
    if (c == '#') {
        rect_l(x, y, TILE, 3, plat_col);
        rect_l(x + 1, y + 5, 6, 2, plat_col);
        return;
    }
    if (c == 'c' || c == 'd') {
        int h = (c == 'c') ? 3 : 1;
        rect_l(x, y, TILE, h, COL_DAN);
        rect_l(x + 1, y + h + 1, 2, 2, COL_DAN);
        rect_l(x + 5, y + h + 1, 2, 2, COL_DAN);
        return;
    }
    if (c == '<' || c == '>') {
        int off = (frame_no >> 2) & 3;
        int i;
        rect_l(x, y, TILE, 3, wall_col);
        for (i = 0; i < 2; i++) {
            int cx = (c == '>') ? x + ((off + i * 4) & 7)
                                : x + 7 - ((off + i * 4) & 7);
            rect_l(cx, y + 4, 2, 2, COL_FG);
        }
        rect_l(x + 1, y + 6, 2, 2, wall_col);
        rect_l(x + 5, y + 6, 2, 2, wall_col);
        return;
    }
    if (c == '^') {
        rect_l(x, y + 6, TILE, 2, COL_DAN);
        rect_l(x + 1, y + 3, 2, 3, COL_FG);
        rect_l(x + 5, y + 3, 2, 3, COL_FG);
        return;
    }
    if (c == 'W') {
        rect_l(x, y, TILE, TILE, wall_col);
        rect_l(x + 2, y + 2, 4, 4, COL_BG);
        return;
    }
    if (c == '*') {
        unsigned char ic = (frame_no & 8) ? COL_FG : COL_DAN;
        int kind = item_kind;
        if (kind == 0) {                /* chave */
            rect_l(x + 1, y + 1, 4, 4, ic);
            rect_l(x + 2, y + 2, 2, 2, COL_BG);
            rect_l(x + 4, y + 4, 3, 2, ic);
            rect_l(x + 6, y + 6, 1, 2, ic);
        } else if (kind == 1) {         /* gema */
            rect_l(x + 2, y + 1, 4, 2, ic);
            rect_l(x + 1, y + 3, 6, 2, ic);
            rect_l(x + 3, y + 5, 2, 2, ic);
        } else if (kind == 2) {         /* moeda */
            rect_l(x + 2, y + 1, 4, 6, ic);
            rect_l(x + 3, y + 2, 2, 4, COL_BG);
        } else {                        /* frasco */
            rect_l(x + 3, y, 2, 2, ic);
            rect_l(x + 2, y + 2, 4, 5, ic);
            rect_l(x + 3, y + 4, 2, 2, COL_BG);
        }
        return;
    }
}

/* redesenha os ladrilhos sob uma caixa (apagar sprite) */
static void erase_box(int x, int y, int w, int h)
{
    int c0 = x >> 3, c1 = (x + w - 1) >> 3;
    int r0 = (y - PLAY_Y) >> 3, r1 = (y + h - 1 - PLAY_Y) >> 3;
    int c, r;
    if (y < PLAY_Y) r0 = 0;
    if (c0 < 0) c0 = 0;
    if (c1 > 31) c1 = 31;
    if (r0 < 0) r0 = 0;
    if (r1 > 15) r1 = 15;
    for (r = r0; r <= r1; r++)
        for (c = c0; c <= c1; c++)
            draw_tile(c, r);
    /* a saida nao esta na grade: redesenha se a caixa a tocou */
    if (x < dbg_exit_x + 8 && x + w > dbg_exit_x &&
        y < dbg_exit_y + 16 && y + h > dbg_exit_y) {
        extern void draw_exit(void);
        draw_exit();
    }
}

void draw_exit(void)
{
    int x = dbg_exit_x, y = dbg_exit_y;
    unsigned char dc = (items_left == 0 && (frame_no & 8))
                       ? COL_FG : plat_col;
    rect_l(x, y, 8, 16, COL_BG);
    rect_l(x, y, 8, 2, dc);
    rect_l(x, y, 2, 16, dc);
    rect_l(x + 6, y, 2, 16, dc);
    if (items_left == 0) {
        rect_l(x + 3, y + 4, 2, 8, COL_FG);    /* porta aberta */
    } else {
        rect_l(x + 2, y + 2, 4, 14, wall_col); /* porta fechada */
        rect_l(x + 3, y + 7, 2, 2, COL_DAN);
    }
}

static void draw_willy(int x, int y)
{
    int leg = (walk_frame >> 2) & 1;
    if ((game_state == 2 || invuln > 0) && (frame_no & 4))
        return;                         /* pisca ao morrer */
    rect_l(x + 1, y, 6, 2, COL_DAN);            /* chapeu */
    rect_l(x, y + 2, 8, 1, COL_DAN);
    rect_l(x + 2, y + 3, 4, 3, COL_FG);         /* cabeca */
    rect_l(x + (facing > 0 ? 5 : 2), y + 4, 1, 1, COL_BG);
    rect_l(x + 1, y + 6, 6, 4, COL_ACC);        /* macacao */
    rect_l(x + 1, y + 6, 6, 1, COL_FG);
    if (!grounded) {
        rect_l(x + 1, y + 10, 2, 4, COL_ACC);
        rect_l(x + 5, y + 10, 2, 3, COL_ACC);
    } else if (leg) {
        rect_l(x + 1, y + 10, 2, 4, COL_ACC);
        rect_l(x + 5, y + 10, 2, 4, COL_DAN);
    } else {
        rect_l(x + 1, y + 10, 2, 4, COL_DAN);
        rect_l(x + 5, y + 10, 2, 4, COL_ACC);
    }
}

static void draw_enemy(struct enemy *e, int idx)
{
    int x = e->px, y = e->py;
    int kind = e->kind;
    unsigned char bc = (idx & 1) ? COL_ACC : COL_DAN;
    int leg = (frame_no >> 3) & 1;
    if (kind == 0) {                    /* amoeba */
        rect_l(x + 1, y + 2, 6, 7, bc);
        rect_l(x, y + 4, 8, 4, bc);
        rect_l(x + 2, y + 4, 1, 1, COL_BG);
        rect_l(x + 5, y + 4, 1, 1, COL_BG);
    } else if (kind == 1) {             /* telefone mutante */
        rect_l(x + 1, y + 3, 6, 7, bc);
        rect_l(x, y + 1, 8, 2, COL_FG);
        rect_l(x + 3, y + 5, 2, 2, COL_BG);
        rect_l(x + 7, y, 1, 3, COL_FG);
    } else if (kind == 2) {             /* pinguim */
        rect_l(x + 2, y, 4, 3, bc);
        rect_l(x + 1, y + 3, 6, 7, bc);
        rect_l(x + 3, y + 4, 2, 5, COL_FG);
        rect_l(x + 3, y + 1, 2, 1, COL_DAN);
    } else if (kind == 3) {             /* robo */
        rect_l(x + 1, y + 1, 6, 4, bc);
        rect_l(x + 2, y + 2, 1, 1, COL_FG);
        rect_l(x + 5, y + 2, 1, 1, COL_FG);
        rect_l(x + 3, y, 2, 1, COL_DAN);
        rect_l(x + 1, y + 5, 6, 4, wall_col);
    } else if (kind == 4) {             /* canguru */
        rect_l(x + 2, y, 2, 3, bc);
        rect_l(x + 5, y, 2, 3, bc);
        rect_l(x + 2, y + 3, 5, 6, bc);
        rect_l(x + 6, y + 8, 2, 3, bc);
    } else {                            /* morcego */
        rect_l(x, y + 2, 3, 3, bc);
        rect_l(x + 5, y + 2, 3, 3, bc);
        rect_l(x + 3, y + 1, 2, 7, bc);
        rect_l(x + 3, y + 3, 1, 1, COL_FG);
        rect_l(x + 4, y + 3, 1, 1, COL_FG);
    }
    rect_l(x + 1, y + 10, 2, leg ? 2 : 1, COL_DAN);
    rect_l(x + 5, y + 10, 2, leg ? 1 : 2, COL_DAN);
}

static void draw_mover(void)
{
    rect_l(mover_x, mover_y, 24, 4, wall_col);
    rect_l(mover_x, mover_y, 24, 1, COL_FG);
    rect_l(mover_x + 2, mover_y + 4, 3, 2, wall_col);
    rect_l(mover_x + 19, mover_y + 4, 3, 2, wall_col);
}

static void draw_hud(void)
{
    int i;
    rect_fill(0, 0, SCR_W, PLAY_Y, COL_BG);
    draw_text(2, 3, "PONTOS", COL_TEXT, 1);
    draw_num(28, 3, score, 6, COL_FG);
    draw_text(SCR_W / 2 + 2, 3, "RECORDE", COL_TEXT, 1);
    draw_num(SCR_W / 2 + 30, 3, hi_score, 6, COL_FG);
    draw_text(2, 13, "CAVERNA", COL_TEXT, 1);
    draw_num(32, 13, cavern, 2, COL_FG);
    draw_text(44, 13, "/20", COL_TEXT, 1);
    draw_text(SCR_W - 34, 13, "VIDAS", COL_TEXT, 1);
    for (i = 0; i < lives && i < 6; i++)
        rect_fill(SCR_W - 12 + i * 2, 13, 1, 5, COL_DAN);
    rect_fill(0, PLAY_Y - 2, SCR_W, 1, plat_col);
    hud_dirty = 0;
}

static void draw_air_bar(void)
{
    int i, maxair;
    maxair = cav_meta[cavern - 1].air;
    rect_fill(14, 168, SCR_W - 16, 6, COL_BG);
    rect_fill(14, 168, SCR_W - 16, 1, plat_col);
    rect_fill(14, 173, SCR_W - 16, 1, plat_col);
    i = (air >> 1) * (SCR_W - 18) / (maxair >> 1); /* sem overflow */
    if (i > 0)
        rect_fill(15, 169, i, 4, air < 30 ? COL_DAN : COL_ACC);
}

static void draw_bottom(void)
{
    rect_fill(0, 152, SCR_W, 40, COL_BG);
    draw_text_c(156, cav_names[cavern - 1], COL_TEXT, 1);
    draw_text(2, 168, "AR", COL_TEXT, 1);
    draw_air_bar();
    if (items_left > 0) {
        draw_text(2, 182, "ITENS", COL_TEXT, 1);
        draw_num(26, 182, items_left, 1, COL_FG);
    } else {
        draw_text_c(182, "SAIDA ABERTA!", COL_FG, 1);
    }
    air_dirty = 0;
}

static void draw_cavern_static(void)
{
    int c, r;
    clear_screen();
    draw_hud();
    static_draw = 1;
    rect_l(0, PLAY_Y, 8, 128, wall_col);
    rect_l(248, PLAY_Y, 8, 128, wall_col);
    rect_l(0, PLAY_Y, 256, 8, wall_col);
    for (r = 1; r < 16; r++)
        for (c = 1; c < 31; c++) {
            if (grid[(r << 5) + c] == '.' &&
                ((c * 7 + r * 13 + cavern * 5) & 15) != 0)
                continue;       /* fundo ja limpo */
            draw_tile(c, r);
        }
    static_draw = 0;
    draw_exit();
    if (mover_active)
        draw_mover();
    draw_bottom();
}

/* ---------------- montagem da caverna ---------------- */

static void setup_cavern(int keep_items)
{
    const struct cavmeta *m = &cav_meta[cavern - 1];
    int i, c, r;
    plat_col = COL_ACC;
    wall_col = COL_DAN;
    item_kind = cavern % 4;
#if !VIDEO_RG6
    if ((cavern % 3) == 1) { plat_col = COL_DAN; wall_col = COL_ACC; }
    if ((cavern % 3) == 2) { plat_col = COL_FG; wall_col = COL_DAN; }
#endif
    for (r = 0; r < 16; r++)
        memcpy(grid + (r << 5), cav_maps[cavern - 1][r], 32);
    conv_n = 0;
    {
        int ii = 0;
        for (r = 0; r < 16; r++)
            for (c = 0; c < 32; c++) {
                if (grid[(r << 5) + c] == '*' && ii < 5) {
                    item_xy[ii][0] = c; item_xy[ii][1] = r; ii++;
                }
                if ((grid[(r << 5) + c] == '<' || grid[(r << 5) + c] == '>') && conv_n < 16) {
                    conv_xy[conv_n][0] = c; conv_xy[conv_n][1] = r;
                    conv_n++;
                }
            }
    }
    if (!keep_items) {
        collected_n = 0;
        items_left = 5;
    } else {
        items_left = 5 - collected_n;
        for (i = 0; i < collected_n; i++)
            grid[(collected_xy[i][1] << 5) + collected_xy[i][0]] = '.';
    }
    willy_x = m->sx << 3;
    willy_y = PLAY_Y + (m->sy << 3) - WILLY_H;
    willy_fy = willy_y << 4;
    dbg_exit_x = m->ex << 3;
    dbg_exit_y = PLAY_Y + (m->ey << 3) - 16;
    vx = 0; vy = 0; facing = 1; grounded = 1; on_mover = 0;
    invuln = 60;
    fall_from = willy_y;
    air = m->air;
    air_timer = 0;
    crumble_gone = 0;
    for (i = 0; i < MAX_EN; i++) {
        const struct enmeta *e = &cav_enemies[cavern - 1][i];
        enemies[i].active = (i < m->nen);
        enemies[i].axis = e->axis;
        enemies[i].fx = e->x << 7;
        enemies[i].fy = (PLAY_Y + (e->y << 3) - EN_H) << 4;
        if (e->axis) {
            enemies[i].lo = e->lo << 7;
            enemies[i].hi = e->hi << 7;
        } else {
            enemies[i].lo = (PLAY_Y + (e->lo << 3) - EN_H) << 4;
            enemies[i].hi = (PLAY_Y + (e->hi << 3) - EN_H) << 4;
        }
        enemies[i].dir = 1;
        enemies[i].kind = (cavern + i) % 6;
        enemies[i].px = enemies[i].fx >> 4;
        enemies[i].py = enemies[i].fy >> 4;
        enemies[i].drawn = 0;
    }
    dbg_enemy_x = enemies[0].px;
    dbg_enemy_y = enemies[0].py;
    mover_active = (m->mx0 >= 0);
    mover_axis = m->maxis;
    mover_x0 = m->mx0 << 3;
    mover_y0 = PLAY_Y + (m->my0 << 3);
    mover_x1 = m->mx1 << 3;
    mover_y1 = PLAY_Y + (m->my1 << 3);
    mover_x = mover_x0;
    mover_y = mover_y0;
    mover_dir = 1;
    mover_drawn = 0;
    dbg_mover_x = mover_x;
    dbg_mover_y = mover_y;
    willy_drawn = 0;
    hud_dirty = 1;
    air_dirty = 1;
    draw_cavern_static();
}

static void start_game(void)
{
    score = 0;
    lives = 3;
    cavern = 1;
    deaths = 0;
    completed = 0;
    jumps = 0;
    conveyor_pushes = 0;
    next_extra = 10000;
    game_state = 1;
    setup_cavern(0);
    mirror_score();
}

static void die(void)
{
    if (game_state != 1)
        return;
    if (invuln > 0)
        return;
    game_state = 2;
    state_timer = 45;
    deaths++;
    sfx_start(5);
}

static void complete_cavern(void)
{
    bonus = air * 2;
    add_score(bonus);
    completed++;
    game_state = 3;
    state_timer = 45;
    sfx_start(4);
    rect_fill(SCR_W / 4, 70, SCR_W / 2, 34, COL_BG);
    rect_fill(SCR_W / 4, 70, SCR_W / 2, 1, COL_FG);
    rect_fill(SCR_W / 4, 103, SCR_W / 2, 1, COL_FG);
    draw_text_c(78, "CAVERNA COMPLETA!", COL_FG, 1);
    draw_text_c(90, "BONUS DE AR", COL_TEXT, 1);
    draw_num(SCR_W / 2 + 26, 90, bonus, 3, COL_FG);
}

/* ---------------- fisica ---------------- */

static int wall_at(int x, int y)
{
    /* parede solida no corpo (plataformas sao atravessaveis) */
    int c0 = (x + 1) >> 3, c1 = (x + WILLY_W - 2) >> 3;
    int r0 = (y - PLAY_Y) >> 3, r1 = (y + WILLY_H - 2 - PLAY_Y) >> 3;
    int c, r;
    if (y < PLAY_Y) r0 = 0;
    for (r = r0; r <= r1; r++)
        for (c = c0; c <= c1; c++)
            if (tile_at(c, r) == 'W')
                return 1;
    return 0;
}

static char floor_under(void)
{
    /* ladrilho sob os pes, se os pes estao alinhados num topo */
    int feet = willy_y + WILLY_H;
    int row, c;
    if (((feet - PLAY_Y) & 7) != 0)
        return '.';
    row = (feet - PLAY_Y) >> 3;
    for (c = (willy_x + 1) >> 3; c <= (willy_x + WILLY_W - 2) >> 3; c++) {
        char t = tile_at(c, row);
        if (is_floor(t))
            return t;
    }
    return '.';
}

static int standing_on_mover(void)
{
    if (!mover_active)
        return 0;
    if (willy_y + WILLY_H != mover_y)
        return 0;
    if (willy_x + WILLY_W - 2 < mover_x)
        return 0;
    if (willy_x + 1 > mover_x + 23)
        return 0;
    return 1;
}

static void try_move_x(int dx)
{
    int step = dx > 0 ? 1 : -1;
    int n = iabs(dx);
    while (n-- > 0) {
        if (wall_at(willy_x + step, willy_y))
            return;
        willy_x += step;
        if (willy_x < 8) willy_x = 8;
        if (willy_x > 240) willy_x = 240;
    }
}

static void update_willy(int input)
{
    int dir = 0;
    char under;
    if (input & MOVE_LEFT) dir = -1;
    if (input & MOVE_RIGHT) dir = 1;
    if (grounded) {
        vx = dir * 2;
        if (dir != 0) {
            facing = dir;
            walk_frame++;
        }
        under = floor_under();
        if (under == '<') { try_move_x(-1); conveyor_pushes++; }
        if (under == '>') { try_move_x(1); conveyor_pushes++; }
        if (under == 'c' || under == 'd') {
            if ((frame_no & 15) == 0) {
                int row = (willy_y + WILLY_H - PLAY_Y) >> 3;
                int c = (willy_x + WILLY_W / 2) >> 3;
                if (tile_at(c, row) == 'c') {
                    grid[(row << 5) + c] = 'd';
                    draw_tile(c, row);
                } else if (tile_at(c, row) == 'd') {
                    grid[(row << 5) + c] = '.';
                    draw_tile(c, row);
                    crumble_gone++;
                }
            }
        }
        if (input & MOVE_JUMP) {
            vy = -80;
            grounded = 0;
            on_mover = 0;
            jumps++;
            fall_from = willy_y;
            sfx_start(1);
        }
    }
    try_move_x(vx);
    if (!grounded) {
        int prev_feet = willy_y + WILLY_H;
        int new_y;
        vy += 7;
        if (vy > 96) vy = 96;
        if (vy > 0 && fall_from > willy_y)
            fall_from = willy_y;
        willy_fy += vy;
        new_y = willy_fy >> 4;
        if (vy < 0 && wall_at(willy_x, new_y)) {
            vy = 0;
            new_y = willy_y;
            willy_fy = new_y << 4;
        }
        willy_y = new_y;
        if (vy > 0) {
            int feet = willy_y + WILLY_H;
            int row = (feet - PLAY_Y) >> 3;
            int top = PLAY_Y + (row << 3);
            if (prev_feet <= top && feet >= top && row >= 0 && row < 16) {
                int c, landed = 0;
                for (c = (willy_x + 1) >> 3;
                     c <= (willy_x + WILLY_W - 2) >> 3; c++)
                    if (is_floor(tile_at(c, row)))
                        landed = 1;
                if (landed) {
                    willy_y = top - WILLY_H;
                    willy_fy = willy_y << 4;
                    if (willy_y - fall_from > 44) {
                        die();          /* queda alta demais */
                        return;
                    }
                    vy = 0;
                    grounded = 1;
                }
            }
            if (!grounded && mover_active &&
                prev_feet <= mover_y && feet >= mover_y &&
                willy_x + WILLY_W - 2 >= mover_x &&
                willy_x + 1 <= mover_x + 23) {
                willy_y = mover_y - WILLY_H;
                willy_fy = willy_y << 4;
                if (willy_y - fall_from > 44) {
                    die();
                    return;
                }
                vy = 0;
                grounded = 1;
                on_mover = 1;
            }
        }
        if (willy_y > PLAY_Y + 128) {
            die();                      /* caiu da caverna */
            return;
        }
    } else {
        /* ainda apoiado? */
        if (standing_on_mover()) {
            on_mover = 1;
        } else {
            on_mover = 0;
            if (floor_under() == '.') {
                grounded = 0;
                vy = 0;
                fall_from = willy_y;
            }
        }
    }
    /* espinhos, itens, saida, guardioes */
    {
        int c0 = (willy_x + 1) >> 3, c1 = (willy_x + WILLY_W - 2) >> 3;
        int r0 = (willy_y - PLAY_Y) >> 3;
        int r1 = (willy_y + WILLY_H - 1 - PLAY_Y) >> 3;
        int c, r, i;
        if (willy_y < PLAY_Y) r0 = 0;
        for (r = r0; r <= r1; r++) {
            for (c = c0; c <= c1; c++) {
                char t = tile_at(c, r);
                if (t == '^') {
                    die();
                    return;
                }
                if (t == '*') {
                    grid[(r << 5) + c] = '.';
                    draw_tile(c, r);
                    if (collected_n < 5) {
                        collected_xy[collected_n][0] = c;
                        collected_xy[collected_n][1] = r;
                        collected_n++;
                    }
                    items_left--;
                    add_score(100);
                    air_dirty = 2;
                    sfx_start(3);
                    if (items_left == 0)
                        draw_exit();
                }
            }
        }
        if (items_left == 0 &&
            willy_x + WILLY_W > dbg_exit_x && willy_x < dbg_exit_x + 8 &&
            willy_y + WILLY_H > dbg_exit_y && willy_y < dbg_exit_y + 16) {
            complete_cavern();
            return;
        }
        for (i = 0; i < MAX_EN; i++) {
            struct enemy *e = &enemies[i];
            if (!e->active)
                continue;
            if (willy_x + WILLY_W - 2 > e->px + 1 &&
                willy_x + 2 < e->px + EN_W - 1 &&
                willy_y + WILLY_H - 2 > e->py &&
                willy_y + 2 < e->py + EN_H) {
                die();
                return;
            }
        }
    }
}

static void update_enemies_mover(void)
{
    int i, speed = 11 + cavern / 2;
    mover_dx = 0;
    mover_dy = 0;
    if (mover_active) {
        if (mover_axis) {
            mover_x += mover_dir;
            mover_dx = mover_dir;
            if (mover_x >= mover_x1) { mover_x = mover_x1; mover_dir = -1; }
            if (mover_x <= mover_x0) { mover_x = mover_x0; mover_dir = 1; }
        } else {
            mover_y += mover_dir;
            mover_dy = mover_dir;
            if (mover_y >= mover_y1) { mover_y = mover_y1; mover_dir = -1; }
            if (mover_y <= mover_y0) { mover_y = mover_y0; mover_dir = 1; }
        }
        dbg_mover_x = mover_x;
        dbg_mover_y = mover_y;
        if (on_mover && grounded) {
            willy_x += mover_dx;
            willy_y = mover_y - WILLY_H;
            willy_fy = willy_y << 4;
        }
    }
    for (i = 0; i < MAX_EN; i++) {
        struct enemy *e = &enemies[i];
        if (!e->active)
            continue;
        if (e->axis) {
            e->fx += e->dir * speed;
            if (e->fx >= e->hi) { e->fx = e->hi; e->dir = -1; }
            if (e->fx <= e->lo) { e->fx = e->lo; e->dir = 1; }
        } else {
            e->fy += e->dir * speed;
            if (e->fy >= e->hi) { e->fy = e->hi; e->dir = -1; }
            if (e->fy <= e->lo) { e->fy = e->lo; e->dir = 1; }
        }
        e->px = e->fx >> 4;
        e->py = e->fy >> 4;
    }
    dbg_enemy_x = enemies[0].px;
    dbg_enemy_y = enemies[0].py;
}

/* ---------------- render incremental ---------------- */

static int boxes_overlap(int ax, int ay, int aw, int ah,
                         int bx, int by, int bw, int bh)
{
    if (ax + aw <= bx) return 0;
    if (bx + bw <= ax) return 0;
    if (ay + ah <= by) return 0;
    if (by + bh <= ay) return 0;
    return 1;
}

static void render(void)
{
    int i;
    int willy_dirty;
    if (game_state == 3)
        return;
    willy_dirty = 0;
    if (!willy_drawn || willy_x != willy_px || willy_y != willy_py)
        willy_dirty = 1;
    if (((walk_frame >> 2) & 1) != willy_dleg || facing != willy_dfacing)
        willy_dirty = 1;
    if (game_state == 2 || invuln > 0)
        willy_dirty = 1;                /* piscando */
    for (i = 0; i < MAX_EN; i++) {
        struct enemy *e = &enemies[i];
        if (!e->active || !e->drawn)
            continue;
        if (e->px == e->dpx && e->py == e->dpy &&
            ((frame_no >> 3) & 1) == e->dphase)
            continue;                   /* nao mudou: nao redesenha */
        erase_box(e->dpx, e->dpy, EN_W, EN_H);
        e->drawn = 0;
        if (boxes_overlap(e->dpx, e->dpy, EN_W, EN_H,
                          willy_x, willy_y, WILLY_W, WILLY_H))
            willy_dirty = 1;
    }
    if (mover_active && mover_drawn &&
        (mover_x != mover_px || mover_y != mover_py)) {
        erase_box(mover_px, mover_py, 24, 6);
        mover_drawn = 0;
        if (boxes_overlap(mover_px, mover_py, 24, 6,
                          willy_x, willy_y, WILLY_W, WILLY_H))
            willy_dirty = 1;
    }
    if (willy_dirty && willy_drawn) {
        erase_box(willy_px, willy_py, WILLY_W, WILLY_H);
        willy_drawn = 0;
    }
    /* itens e saida piscam; esteiras animam */
    if ((frame_no & 7) == 0) {
        for (i = 0; i < 5; i++)
            if (grid[(item_xy[i][1] << 5) + item_xy[i][0]] == '*')
                draw_tile(item_xy[i][0], item_xy[i][1]);
        for (i = 0; i < conv_n; i++)
            draw_tile(conv_xy[i][0], conv_xy[i][1]);
        if (game_state == 1)
            draw_exit();
    }
    if (mover_active && !mover_drawn) {
        draw_mover();
        mover_px = mover_x;
        mover_py = mover_y;
        mover_drawn = 1;
    }
    for (i = 0; i < MAX_EN; i++) {
        if (enemies[i].active && !enemies[i].drawn) {
            draw_enemy(&enemies[i], i);
            enemies[i].dpx = enemies[i].px;
            enemies[i].dpy = enemies[i].py;
            enemies[i].dphase = (frame_no >> 3) & 1;
            enemies[i].drawn = 1;
        }
    }
    if (willy_dirty && (game_state == 1 || game_state == 2)) {
        draw_willy(willy_x, willy_y);
        willy_px = willy_x;
        willy_py = willy_y;
        willy_dleg = (walk_frame >> 2) & 1;
        willy_dfacing = facing;
        willy_drawn = 1;
    }
    if (hud_dirty) {
        int i;
        rect_fill(28, 3, 24, 5, COL_BG);
        draw_num(28, 3, score, 6, COL_FG);
        rect_fill(SCR_W - 12, 13, 12, 5, COL_BG);
        for (i = 0; i < lives && i < 6; i++)
            rect_fill(SCR_W - 12 + i * 2, 13, 1, 5, COL_DAN);
        hud_dirty = 0;
    }
    if (air_dirty == 2) {
        rect_fill(0, 182, SCR_W, 7, COL_BG);
        if (items_left > 0) {
            draw_text(2, 182, "ITENS", COL_TEXT, 1);
            draw_num(26, 182, items_left, 1, COL_FG);
        } else {
            draw_text_c(182, "SAIDA ABERTA!", COL_FG, 1);
        }
    } else if (air_dirty)
        draw_air_bar();
    air_dirty = 0;
}


/* ---------------- partida ---------------- */

static void play_game(void)
{
    unsigned int last_ticks;
    start_game();
    last_ticks = ticks;
    while (game_state != 4 && game_state != 5) {
        int input, dt, step;
        unsigned int now = ticks;
        dt = (int)((now - last_ticks) / 12U);
        last_ticks = now;
        if (dt < 1) dt = 1;
        if (dt > 3) dt = 3;
        input = read_input();
        for (step = 0; step < dt; step++) {
            frame_no++;
            if (game_state == 1) {
                if (invuln > 0) invuln--;
                update_enemies_mover();
                update_willy(input);
                if (game_state == 1) {
                    if (++air_timer >= 15) {
                        air_timer = 0;
                        air--;
                        air_dirty = 1;
                        if (air == 30 || air == 20 || air == 10)
                            sfx_start(7);
                        if (air <= 0) {
                            air = 0;
                            die();
                        }
                    }
                }
            } else if (game_state == 2) {
                if (--state_timer <= 0) {
                    lives--;
                    hud_dirty = 1;
                    if (lives <= 0) {
                        game_state = 4;
                    } else {
                        game_state = 1;
                        setup_cavern(1);
                    }
                }
            } else if (game_state == 3) {
                if (--state_timer <= 0) {
                    if (cavern >= NCAV) {
                        game_state = 5;
                    } else {
                        cavern++;
                        game_state = 1;
                        setup_cavern(0);
                    }
                }
            }
        }
        render();
        sfx_tick(dt, 0);
        frame_wait();
    }
}

/* ---------------- titulo e fim ---------------- */

static void draw_title(void)
{
    int i;
    game_state = 0;
    cavern = 1;
    plat_col = COL_ACC;
    wall_col = COL_DAN;
    item_kind = cavern % 4;
    items_left = 5;
    clear_screen();
    draw_text_c(10, "MANIC MINER", COL_FG, TITLE_SCALE);
    draw_text_c(10 + 6 * TITLE_SCALE + 2, "MC-1000", COL_ACC, 2);
    rect_fill(0, 52, SCR_W, 9, COL_DAN);
    draw_text_c(54, "REQUER ROM B + PL48 48KB", COL_BG, 1);
    /* faixa de caverna decorativa */
    for (i = 0; i < 32; i++) {
        grid[(15 << 5) + i] = '#';
        grid[(12 << 5) + i] = (i > 3 && i < 12) ? '#' : '.';
        grid[(9 << 5) + i] = (i > 18 && i < 28) ? 'c' : '.';
    }
    {
        int c, r;
        for (r = 9; r < 16; r++)
            for (c = 0; c < 32; c++) {
                if (r != 9 && r != 12 && r != 15)
                    grid[(r << 5) + c] = '.';
                draw_tile(c, r);
            }
    }
    facing = 1;
    grounded = 1;
    walk_frame = 0;
    draw_willy(40, PLAY_Y + 120 - WILLY_H);
    {
        struct enemy demo;
        demo.kind = 1;
        demo.px = 190;
        demo.py = PLAY_Y + 120 - EN_H;
        draw_enemy(&demo, 1);
        demo.kind = 2;
        demo.px = 96;
        demo.py = PLAY_Y + 96 - EN_H;
        draw_enemy(&demo, 2);
    }
    draw_text_c(66, "20 CAVERNAS - 5 ITENS EM CADA", COL_TEXT, 1);
    draw_text_c(76, "ABRA A SAIDA ANTES DO AR ACABAR", COL_TEXT, 1);
    draw_text_c(160, "O/P LADOS - M PULA", COL_TEXT, 1);
    draw_text_c(170, "JOYSTICK: DIRECOES + FOGO PULA", COL_TEXT, 1);
    draw_text_c(182, "DR MARCELO COELHO SILVA", COL_ACC, 1);
}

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
            rect_fill(0, y, SCR_W, 7, COL_BG);
            if ((frame_no >> 4) & 1)
                draw_text_c(y, prompt, COL_FG, 1);
        }
    }
}

static void title_screen(void)
{
    draw_title();
    wait_fire(88, "M TECLADO - FOGO JOYSTICK");
    control_joystick_mode = input_fire_joy && !input_fire_key;
    rng_state ^= (unsigned int)ticks;
    sound_off();
}

static void end_screen(int won)
{
    int bw = SCR_W * 3 / 4, bx = (SCR_W - bw) / 2;
    sfx_start(won ? 6 : 5);
    rect_fill(bx, 56, bw, 72, COL_BG);
    rect_fill(bx, 56, bw, 1, COL_FG);
    rect_fill(bx, 127, bw, 1, COL_FG);
    draw_text_c(64, won ? "VOCE VENCEU!" : "FIM DE JOGO", COL_FG, 2);
    if (won)
        draw_text_c(80, "AS 20 CAVERNAS!", COL_TEXT, 1);
    draw_text(bx + 16, 92, "PONTOS", COL_TEXT, 1);
    draw_num(bx + 44, 92, score, 6, COL_FG);
    draw_text(bx + 16, 102, "RECORDE", COL_TEXT, 1);
    draw_num(bx + 48, 102, hi_score, 6, COL_FG);
    wait_fire(116, "FOGO VOLTA");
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
    memset((void *)page, 0xFF, 256);
    *MC_PLAY = 0x01;
    *MC_PLAYMX = 0x01;
    *MC_HEAD = 0x00;
    *MC_RCRDPT = 0x010B;
    memset((void *)MC_RECORD, 0, 16);
    memset((void *)MC_KEY0, 0xFF, 4);
    *MC_JOB = 0xC9;
    *MC_SCOREA = 0;
    *MC_SCOREB = 0;
    *MC_SHAPE0 = 0xFF;
    *MC_JOBM = 0xC9;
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
    __asm__("\tdi\n");
    /* pilha no topo da PL48: exige os 48 KB (ROM B + PL48) */
    __asm__("\tld sp,$BFF0\n");
    gaming_mode_init();
    z80_outp(0x80, VIDEO_PORT);
    ay_init();
    *(unsigned char *)0x0038 = 0xC3;
    *(unsigned int *)0x0039 = (unsigned int)tick_isr;
    ticks = 0;
    next_frame = 0;
    __asm__("\tei\n");
    for (;;) {
        title_screen();
        play_game();
        if (score > hi_score)
            hi_score = score;
        mirror_score();
        sound_off();
        end_screen(game_state == 5);
    }
    return 0;
}
