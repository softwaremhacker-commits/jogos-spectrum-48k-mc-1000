/*
 * JET SET WILLY MC-1000 - conversao homebrew para o CCE MC-1000
 * ------------------------------------------------------------
 * Recriacao ORIGINAL, escrita do zero em C (z88dk, alvo +mc1000),
 * das regras classicas do Jet Set Willy (Software Projects,
 * ZX Spectrum 48 KB, 1984): depois da festa, Willy precisa
 * recolher todos os itens espalhados pela mansao e voltar para
 * a cama do quarto principal antes da meia-noite, desviando dos
 * guardioes, das esteiras, dos pisos frageis e das quedas.
 * Nenhum codigo, desenho, som ou layout de sala do original foi
 * copiado e nenhuma ROM foi usada: as 40 salas, os guardioes, os
 * itens e os sons sao proprios, feitos para o MC-1000.
 * Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.
 *
 * Conjunto "Spectrum 48k - MC 1000". *** REQUER ROM B + PL48
 * (48 KB de RAM): o binario passa de 16 KB e ocupa a RAM da
 * expansao acima de 0x4000; sem a PL48 nao carrega. ***
 *
 * Motor no padrao do Jetpac MC-1000: modo de jogo inicializado
 * (pagina 0x0100-0x01FF, placar espelhado, IRQ da ROM nao
 * encadeada), IRQ propria de 368 Hz so contando ticks, leitura
 * direta da matriz do teclado pelo AY-3-8910 (reg7 reescrito a
 * cada varredura) e desenho incremental (a sala e desenhada na
 * entrada; por quadro so apaga/redesenha quem se moveu,
 * restaurando os tiles por baixo). DUAS versoes de video da
 * mesma fonte:
 *  - RG6/HGR (fiel): 256x192, 2 cores, porta 0x80 = 0x9E.
 *  - CG6 (colorida): 128x192, 4 cores, porta 0x80 = 0x98
 *    (CSS=0: verde/amarelo/azul/vermelho); fundo azul, Willy e
 *    itens amarelos piscando, guardioes vermelhos, plataformas
 *    na cor do tema da sala.
 * Coordenadas logicas: x em unidades (256 por sala; 1 unidade =
 * 1 px no RG6, 0,5 px no CG6), y em pixels relativos ao topo
 * da sala (160 px = 20 tiles de 8). Tiles de 8x8 unidades.
 *
 * Controles: O/P anda, Q (ou M/espaco) pula, A desce na corda.
 * Quem comeca escolhe o modo (Q e o mesmo ponto eletrico do
 * "baixo" do joystick 1): comecar com M = teclado; comecar pelo
 * fogo = joystick (direcoes andam, cima/fogo pula, baixo desce
 * na corda). Nao misturar no meio da partida.
 */

#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <arch/z80.h>
#include "rooms.h"

#ifndef VIDEO_RG6
#define VIDEO_RG6 1
#endif

#define MOVE_RIGHT 1
#define MOVE_LEFT  2
#define MOVE_DOWN  4
#define MOVE_UP    8
#define MOVE_FIRE  16

#if VIDEO_RG6
#define SCR_W       256
#define VIDEO_PORT  0x9E
#define COL_BG      0
#define COL_FG      1
#define COL_ACC     1
#define COL_DAN     1
#define COL_ITEM    1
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
#define COL_ITEM    COL_YELLOW
#define COL_TEXT    COL_YELLOW
#define TITLE_SCALE 2
#endif

#define SCR_H       192
#define HUD_H       12
#define ROOM_Y      14          /* topo da sala na tela */
#define ROOM_H      160         /* 20 tiles */
#define NAME_Y      178
#define WILLY_W     12          /* unidades logicas */
#define WILLY_H     16          /* pixels */
#define GUARD_W     14
#define GUARD_H     14
#define WALK_SPEED  26          /* 1/16 unidade por passo */
#define JUMP_VY     56          /* 1/16 px por passo */
#define GRAVITY     3
#define FALL_DEATH  68          /* queda maior que isto mata */
#define MAX_GUARDS  3
#define CLOCK_START (19 * 60)   /* 19:00 */
#define CLOCK_END   (24 * 60)   /* meia-noite */

static int iabs(int v) { return v < 0 ? -v : v; }

/* retangulo cheio em assembly nos dois formatos de video
 * (bloco do motor dual CG6/RG6 do conjunto; wrapper recorta) */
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
    memset((void *)0x8000, 0x00, 6144);         /* preto */
#else
    memset((void *)0x8000, 0xAA, 6144);         /* azul (2,2,2,2) */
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
    {'T',0x7492}, {'U',0x5B6F}, {'V',0x5B6A}, {'W',0x5B7F}, {'X',0x5AAD}, {'Y',0x5A92},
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

/* ---------------- som (AY-3-8910) ----------------
 * Canal A: efeitos. Ruido no canal C: empuxo, explosoes e
 * decolagem. Mixer 0x5C: IOA saida (bit6=1), IOB entrada
 * (bit7=0), tons A/B ligados, tom C desligado, ruido so no C.
 * A varredura da matriz reescreve este mesmo valor no reg7. */
#define AY_MIXER 0x5C

static int sfx_frames;
static int sfx_kind;    /* 1 pulo 2 queda 3 pegar item 4 sala nova
                           5 morte 6 vitoria 7 meia-noite */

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
 * Y4 (0xEF): espaco=08 */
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
    if (y1 & 0x02) input |= MOVE_UP;      /* joystick cima ou I */
    if (y1 & 0x04) {                      /* Q = baixo do joystick */
        if (control_joystick_mode)
            input |= MOVE_DOWN;           /* joystick: desce na corda */
        else
            input |= MOVE_UP;             /* teclado: Q pula */
    }
    if (!control_joystick_mode && (y1 & 0x01))
        input |= MOVE_DOWN;               /* teclado: A desce */
    if (y1 & 0x08) input |= MOVE_LEFT;    /* joystick esq ou Y */
    if (y1 & 0x10) input |= MOVE_RIGHT;   /* joystick dir ou 1 */
    input_fire_joy = (y1 & 0x20) != 0;    /* fogo ou 9 */
    if (input_fire_joy) input |= MOVE_FIRE;
    {
        static const unsigned char keys[4][3] = {
            {0x7F, 0x02, MOVE_LEFT},   /* O */
            {0xFE, 0x04, MOVE_RIGHT},  /* P */
            {0xDF, 0x02, MOVE_FIRE},   /* M */
            {0xEF, 0x08, MOVE_FIRE}    /* espaco */
        };
        int i;
        input_fire_key = 0;
        for (i = 0; i < 4; i++)
            if (scan_line(keys[i][0]) & keys[i][1]) {
                input |= keys[i][2];
                if (keys[i][2] == MOVE_FIRE)
                    input_fire_key = 1;
            }
    }
    if (input_fire_key) input |= MOVE_FIRE;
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
 * game_state: 0 titulo, 1 jogando, 2 morrendo, 3 fim de jogo,
 * 4 venceu (na cama). Posicoes: fx em 1/16 de unidade logica,
 * fy em 1/16 de pixel relativo ao topo da sala. */

int score, hi_score, lives, room, items_got, game_state;
int willy_x, willy_y, willy_fx, willy_fy, willy_vy;
int on_rope, time_min, deaths, rooms_seen, pl48_ok;
int dbg_item_x, dbg_item_y, dbg_guard_x, dbg_guard_y;
int dbg_warp = -1;              /* gancho de teste: troca de sala */
static int vx, facing, grounded, ground_type, invuln;
static int apex_y, fall_grace, state_timer, frame_no;
static int hud_dirty, clock_frames, prev_input, walk_frame;
static int safe_room, safe_fx, safe_fy;
static unsigned char tiles[20][32];
static unsigned char crumble_hp[20][32];
static unsigned char item_taken[ROOM_COUNT][2];
static unsigned char room_seen[ROOM_COUNT];
static int prev_wx, prev_wy, willy_drawn;
static int item_blink;

struct guard_rt {
    int fx, fy, dir, drawn, px, py;
    const struct guard *def;
};
static struct guard_rt guards[MAX_GUARDS];
static int nguards_rt;
static unsigned char conv_tx[24], conv_ty[24];
static int nconv;

static const struct room *cur(void) { return &rooms[room]; }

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
}

/* retangulo em coordenadas logicas da sala (x unidades, y px
 * relativo ao topo da sala) */
static void lrect(int x, int y, int w, int h, unsigned char c)
{
#if VIDEO_RG6
    rect_fill(x, ROOM_Y + y, w, h, c);
#else
    int px = x >> 1;
    int pw = ((x + w) >> 1) - px;
    rect_fill(px, ROOM_Y + y, pw > 0 ? pw : 1, h, c);
#endif
}

#if VIDEO_RG6
static const unsigned char theme_col[8] = { 1,1,1,1,1,1,1,1 };
#else
static const unsigned char theme_col[8] = {
    COL_YELLOW, COL_GREEN, COL_RED, COL_GREEN,
    COL_RED, COL_YELLOW, COL_GREEN, COL_YELLOW
};
#endif

static void draw_tile(int tx, int ty)
{
    int x = tx * 8, y = ty * 8;
    unsigned char t = tiles[ty][tx];
    unsigned char tc = theme_col[cur()->theme];
    lrect(x, y, 8, 8, COL_BG);
    if (t == 1) {                       /* solido: tijolos */
        lrect(x, y, 8, 8, tc);
        lrect(x, y + 3, 8, 1, COL_BG);
        lrect(x, y + 7, 8, 1, COL_BG);
        lrect(x + ((ty & 1) ? 2 : 5), y, 1, 3, COL_BG);
        lrect(x + ((ty & 1) ? 6 : 3), y + 4, 1, 3, COL_BG);
    } else if (t == 2) {                /* plataforma */
        lrect(x, y, 8, 3, tc);
        lrect(x, y, 8, 1, COL_FG);
        lrect(x + 3, y + 3, 2, 3, tc);
    } else if (t == 3 || t == 4) {      /* esteira */
        int off = (frame_no >> 2) & 3;
        if (t == 3)
            off = 3 - off;
        lrect(x, y, 8, 4, COL_DAN);
        lrect(x, y, 8, 1, COL_FG);
        lrect(x + off, y + 2, 3, 1, COL_BG);
        lrect(x + ((off + 4) & 7), y + 2, 2, 1, COL_BG);
    } else if (t == 5) {                /* piso fragil */
        int hp = crumble_hp[ty][tx];
        lrect(x, y, 8, 3, tc);
        if (hp < 60)
            lrect(x + 2, y, 1, 3, COL_BG);
        if (hp < 30)
            lrect(x + 5, y, 1, 3, COL_BG);
        lrect(x + 1, y + 3, 2, 2, tc);
        lrect(x + 5, y + 3, 2, 2, tc);
    } else if (t == 6) {                /* perigo: espinhos/fogo */
        lrect(x, y + 6, 8, 2, COL_DAN);
        lrect(x + 1, y + 3, 2, 3, COL_DAN);
        lrect(x + 4, y + 1, 2, 5, COL_FG);
        lrect(x + 6, y + 4, 1, 2, COL_DAN);
    } else if (t == 7) {                /* degrau de escada */
        lrect(x, y, 8, 8, tc);
        lrect(x, y, 8, 1, COL_FG);
        lrect(x, y + 4, 8, 1, COL_BG);
    }
}

static void draw_decor_one(int x, int y, int type)
{
    /* x,y em tiles; desenho 16x16 unidades/px */
    int ux = x * 8, uy = y * 8;
    unsigned char tc = theme_col[cur()->theme];
    if (type == 0) {                    /* janela */
        lrect(ux, uy, 14, 16, COL_FG);
        lrect(ux + 2, uy + 2, 10, 12, COL_BG);
        lrect(ux + 6, uy + 2, 2, 12, COL_FG);
        lrect(ux + 2, uy + 7, 10, 2, COL_FG);
    } else if (type == 1) {             /* quadro */
        lrect(ux, uy + 2, 14, 11, tc);
        lrect(ux + 2, uy + 4, 10, 7, COL_BG);
        lrect(ux + 4, uy + 5, 4, 4, COL_DAN);
    } else if (type == 2) {             /* planta */
        lrect(ux + 4, uy + 11, 7, 5, COL_DAN);
        lrect(ux + 6, uy + 4, 3, 8, COL_ACC);
        lrect(ux + 2, uy + 2, 4, 4, COL_ACC);
        lrect(ux + 9, uy + 1, 4, 5, COL_ACC);
    } else if (type == 3) {             /* luminaria */
        lrect(ux + 7, uy, 1, 6, COL_FG);
        lrect(ux + 3, uy + 6, 9, 4, COL_ITEM);
        lrect(ux + 5, uy + 10, 5, 2, COL_FG);
    } else if (type == 4) {             /* estante */
        int i;
        lrect(ux, uy, 14, 16, tc);
        for (i = 0; i < 3; i++) {
            lrect(ux + 1, uy + 1 + i * 5, 3, 4, COL_DAN);
            lrect(ux + 5, uy + 1 + i * 5, 3, 4, COL_FG);
            lrect(ux + 9, uy + 1 + i * 5, 3, 4, COL_ACC);
        }
    } else if (type == 5) {             /* relogio de parede */
        lrect(ux + 2, uy, 11, 11, COL_FG);
        lrect(ux + 4, uy + 2, 7, 7, COL_BG);
        lrect(ux + 7, uy + 3, 1, 4, COL_DAN);
        lrect(ux + 7, uy + 6, 3, 1, COL_DAN);
        lrect(ux + 5, uy + 11, 5, 5, tc);
    } else if (type == 6) {             /* lareira/fornalha */
        lrect(ux, uy + 3, 15, 13, tc);
        lrect(ux + 3, uy + 7, 9, 9, COL_BG);
        lrect(ux + 5, uy + 10, 5, 6, COL_DAN);
        lrect(ux + 6, uy + 8, 3, 4, COL_ITEM);
    } else {                            /* estatua/armadura */
        lrect(ux + 5, uy, 5, 5, COL_FG);
        lrect(ux + 4, uy + 5, 7, 7, tc);
        lrect(ux + 3, uy + 12, 9, 4, COL_FG);
    }
}

static void draw_bed(void)
{
    /* cama do quarto principal, no chao a esquerda */
    lrect(4, 124, 6, 28, theme_col[0]);
    lrect(4, 140, 52, 12, COL_FG);
    lrect(6, 142, 48, 8, COL_BG);
    lrect(10, 136, 14, 6, COL_FG);
    lrect(24, 138, 32, 8, COL_DAN);
    lrect(24, 141, 32, 1, COL_BG);
    lrect(52, 132, 5, 20, theme_col[0]);
}

static void draw_bath(void)
{
    /* banheira do banheiro (sala inicial) */
    lrect(180, 138, 56, 14, COL_FG);
    lrect(183, 141, 50, 8, COL_BG);
    lrect(184, 134, 48, 6, COL_ACC);
    lrect(180, 152, 6, 4, COL_FG);
    lrect(230, 152, 6, 4, COL_FG);
    lrect(226, 118, 4, 16, COL_FG);
    lrect(218, 118, 12, 3, COL_FG);
}

static void draw_rope(void)
{
    int rx;
    if (cur()->rope > 31)
        return;
    rx = cur()->rope * 8 + 3;
    lrect(rx, 8, 2, 140, COL_FG);
    lrect(rx - 2, 8, 6, 3, COL_DAN);
}

static void draw_item_one(int x, int y, int type)
{
    unsigned char c = item_blink ? COL_DAN : COL_ITEM;
    if (type == 0) {                    /* garrafa */
        lrect(x + 3, y, 2, 3, c);
        lrect(x + 2, y + 3, 4, 7, c);
    } else if (type == 1) {             /* copo */
        lrect(x + 1, y, 6, 5, c);
        lrect(x + 3, y + 5, 2, 4, c);
        lrect(x + 1, y + 9, 6, 1, c);
    } else if (type == 2) {             /* prato */
        lrect(x, y + 4, 8, 2, c);
        lrect(x + 2, y + 2, 4, 2, COL_FG);
    } else if (type == 3) {             /* chave */
        lrect(x + 1, y + 1, 4, 4, c);
        lrect(x + 4, y + 4, 4, 2, c);
        lrect(x + 6, y + 6, 2, 3, c);
    } else if (type == 4) {             /* joia */
        lrect(x + 2, y + 1, 4, 3, c);
        lrect(x + 1, y + 4, 6, 2, COL_FG);
        lrect(x + 3, y + 6, 2, 3, c);
    } else if (type == 5) {             /* livro */
        lrect(x + 1, y, 6, 9, c);
        lrect(x + 3, y, 1, 9, COL_BG);
    } else if (type == 6) {             /* vela */
        lrect(x + 3, y, 2, 3, COL_FG);
        lrect(x + 2, y + 3, 4, 7, c);
    } else {                            /* sino */
        lrect(x + 3, y, 2, 2, c);
        lrect(x + 1, y + 2, 6, 6, c);
        lrect(x, y + 8, 8, 2, COL_FG);
    }
}

/* Willy: desenho proprio, pijama listrado e gorro de dormir */
static void draw_willy(void)
{
    int x = willy_x, y = willy_y;
    int mir = facing < 0;
    if (invuln > 0 && (frame_no & 2))
        return;
    /* gorro + cabeca */
    lrect(x + (mir ? 1 : 7), y, 4, 3, COL_DAN);
    lrect(x + 3, y + 2, 6, 4, COL_FG);
    lrect(x + (mir ? 3 : 7), y + 4, 2, 1, COL_BG);
    /* tronco do pijama */
    lrect(x + 3, y + 6, 6, 5, COL_FG);
    lrect(x + 3, y + 8, 6, 1, VIDEO_RG6 ? COL_BG : COL_DAN);
    lrect(x + (mir ? 8 : 1), y + 6, 3, 4, COL_FG);
    /* pernas: alterna andando, encolhe pulando */
    if (!grounded && !on_rope) {
        lrect(x + 2, y + 11, 3, 4, COL_ACC);
        lrect(x + 7, y + 11, 3, 3, COL_ACC);
    } else if (walk_frame & 1) {
        lrect(x + 1, y + 11, 3, 5, COL_ACC);
        lrect(x + 8, y + 11, 3, 4, COL_ACC);
    } else {
        lrect(x + 3, y + 11, 3, 5, COL_ACC);
        lrect(x + 6, y + 11, 3, 5, COL_ACC);
    }
}

/* guardioes: 0 cozinheiro 1 pato 2 monge 3 serra 4 fantasma
 * 5 relogio 6 vassoura 7 morcego 8 Maria (governanta) */
static void draw_guard_one(int x, int y, int type, int dir)
{
    int mir = dir < 0;
    if (type == 8) {                    /* Maria */
        lrect(x + 4, y, 6, 4, COL_FG);
        lrect(x + 3, y - 1, 8, 2, COL_BG);
        lrect(x + 2, y + 4, 10, 6, COL_DAN);
        lrect(x + 5, y + 5, 4, 5, COL_FG);
        lrect(x + 1, y + 10, 12, 4, COL_DAN);
        lrect(x + (mir ? 0 : 11), y + 5, 3, 5, COL_FG);
        return;
    }
    if (type == 3) {                    /* serra circular */
        lrect(x + 2, y + 2, 10, 10, COL_FG);
        lrect(x, y + 5, 14, 4, COL_FG);
        lrect(x + 5, y, 4, 14, COL_FG);
        lrect(x + 5, y + 5, 4, 4, COL_DAN);
        return;
    }
    if (type == 4) {                    /* fantasma */
        lrect(x + 3, y, 8, 10, COL_FG);
        lrect(x + 3, y + 10, 2, 4, COL_FG);
        lrect(x + 6, y + 10, 2, 3, COL_FG);
        lrect(x + 9, y + 10, 2, 4, COL_FG);
        lrect(x + 5, y + 3, 2, 2, COL_BG);
        lrect(x + 8, y + 3, 2, 2, COL_BG);
        return;
    }
    if (type == 7) {                    /* morcego */
        int flap = (frame_no >> 2) & 1;
        lrect(x, y + (flap ? 1 : 5), 5, 3, COL_DAN);
        lrect(x + 9, y + (flap ? 1 : 5), 5, 3, COL_DAN);
        lrect(x + 5, y + 3, 4, 7, COL_DAN);
        lrect(x + 5, y + 1, 1, 3, COL_DAN);
        lrect(x + 8, y + 1, 1, 3, COL_DAN);
        return;
    }
    /* corpo comum com acessorio por tipo */
    lrect(x + 4, y + 3, 6, 4, COL_FG);          /* cabeca */
    lrect(x + 3, y + 7, 8, 5, COL_DAN);         /* corpo */
    lrect(x + 3, y + 12, 3, 2, COL_DAN);
    lrect(x + 8, y + 12, 3, 2, COL_DAN);
    if (type == 0) {                    /* chapeu de cozinheiro */
        lrect(x + 3, y, 8, 3, COL_FG);
    } else if (type == 1) {             /* bico de pato */
        lrect(x + (mir ? 0 : 10), y + 4, 4, 2, COL_ITEM);
        lrect(x + 3, y + 7, 8, 5, COL_ACC);
    } else if (type == 2) {             /* capuz de monge */
        lrect(x + 3, y + 1, 8, 4, COL_ACC);
        lrect(x + 5, y + 3, 4, 3, COL_FG);
    } else if (type == 5) {             /* relogio */
        lrect(x + 3, y + 1, 8, 8, COL_FG);
        lrect(x + 6, y + 3, 1, 3, COL_DAN);
        lrect(x + 6, y + 5, 3, 1, COL_DAN);
    } else {                            /* vassoura */
        lrect(x + 6, y, 2, 9, COL_ITEM);
        lrect(x + 3, y + 9, 8, 5, COL_ACC);
    }
}

static void draw_hud(void)
{
    int i;
    rect_fill(0, 0, SCR_W, HUD_H, COL_BG);
    draw_text(2, 3, "PONTOS", COL_TEXT, 1);
    draw_num(28, 3, score, 6, COL_FG);
#if VIDEO_RG6
    draw_text(SCR_W / 2 - 14, 3, "ITENS", COL_TEXT, 1);
#endif
    draw_num(SCR_W / 2 + 8, 3, items_got, 2, COL_FG);
    draw_text(SCR_W / 2 + 17, 3, "/", COL_TEXT, 1);
    draw_num(SCR_W / 2 + 21, 3, ITEM_TOTAL, 2, COL_FG);
    draw_num(SCR_W - 34, 3, time_min / 60, 2, COL_FG);
    draw_text(SCR_W - 25, 3, ":", COL_TEXT, 1);
    draw_num(SCR_W - 21, 3, time_min % 60, 2, COL_FG);
    for (i = 0; i < lives && i < 7; i++)
        rect_fill(SCR_W - 12 + i * 2, 8, 1, 3, COL_DAN);
    rect_fill(0, HUD_H - 1, SCR_W, 1, COL_ACC);
    hud_dirty = 0;
}

static void draw_name_bar(void)
{
    rect_fill(0, NAME_Y - 2, SCR_W, SCR_H - NAME_Y + 2, COL_BG);
    rect_fill(0, NAME_Y - 2, SCR_W, 1, COL_ACC);
    draw_text_c(NAME_Y + 2, cur()->name, COL_TEXT, 1);
}

/* restaura fundo (tiles, decor, corda, cama/banheira, itens)
 * numa caixa logica - e o "apagar" do desenho incremental */
static void restore_box(int x, int y, int w, int h)
{
    int tx, ty, i;
    int tx0, tx1, ty0, ty1;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (w <= 0 || h <= 0)
        return;
    tx0 = x >> 3; tx1 = (x + w - 1) >> 3;
    ty0 = y >> 3; ty1 = (y + h - 1) >> 3;
    if (tx1 > 31) tx1 = 31;
    if (ty1 > 19) ty1 = 19;
    lrect(x, y, w, h, COL_BG);
    for (ty = ty0; ty <= ty1; ty++)
        for (tx = tx0; tx <= tx1; tx++)
            if (tiles[ty][tx])
                draw_tile(tx, ty);
    for (i = 0; i < cur()->ndecor; i++) {
        int dx = cur()->decors[i].x * 8;
        int dy = cur()->decors[i].y * 8;
        if (dx < x + w && x < dx + 16 && dy < y + h && y < dy + 16)
            draw_decor_one(cur()->decors[i].x, cur()->decors[i].y,
                           cur()->decors[i].type);
    }
    if (cur()->rope <= 31) {
        int rx = cur()->rope * 8 + 3;
        if (rx < x + w && x < rx + 2 && y < 148 && 8 < y + h)
            draw_rope();
    }
    if (room == BED_ROOM && x < 57 && 4 < x + w &&
        y < 152 && 124 < y + h)
        draw_bed();
    if (room == START_ROOM && x < 236 && 180 < x + w &&
        y < 156 && 118 < y + h)
        draw_bath();
    for (i = 0; i < cur()->nitem; i++) {
        if (item_taken[room][i])
            continue;
        if (cur()->items[i].x < x + w && x < cur()->items[i].x + 8 &&
            cur()->items[i].y < y + h && y < cur()->items[i].y + 10)
            draw_item_one(cur()->items[i].x, cur()->items[i].y,
                          cur()->items[i].type);
    }
}

/* ---------------- salas ---------------- */

static void build_tiles(void)
{
    int i, tx, ty;
    memset(tiles, 0, sizeof(tiles));
    memset(crumble_hp, 0, sizeof(crumble_hp));
    for (tx = 0; tx < 32; tx++) {
        tiles[0][tx] = 1;               /* teto */
        tiles[19][tx] = 1;              /* chao */
    }
    if (cur()->top_gap <= 27)
        for (tx = 0; tx < 4; tx++)
            tiles[0][cur()->top_gap + tx] = 0;
    if (cur()->bot_gap <= 27)
        for (tx = 0; tx < 4; tx++)
            tiles[19][cur()->bot_gap + tx] = 0;
    nconv = 0;
    for (i = 0; i < cur()->nplat; i++) {
        const struct plat *p = &cur()->plats[i];
        for (tx = 0; tx < p->len; tx++) {
            tiles[p->y][p->x + tx] = p->type;
            if (p->type == 5)
                crumble_hp[p->y][p->x + tx] = 90;
            if ((p->type == 3 || p->type == 4) && nconv < 24) {
                conv_tx[nconv] = p->x + tx;
                conv_ty[nconv] = p->y;
                nconv++;
            }
        }
    }
    (void)ty;
}

static void setup_guards(void)
{
    int i;
    nguards_rt = cur()->nguard;
    if (nguards_rt > MAX_GUARDS)
        nguards_rt = MAX_GUARDS;
    for (i = 0; i < nguards_rt; i++) {
        guards[i].def = &cur()->guards[i];
        guards[i].fx = cur()->guards[i].x << 4;
        guards[i].fy = cur()->guards[i].y << 4;
        guards[i].dir = 1;
        guards[i].drawn = 0;
    }
    dbg_guard_x = nguards_rt ? cur()->guards[0].x : -1;
    dbg_guard_y = nguards_rt ? cur()->guards[0].y : -1;
    dbg_item_x = -1;
    dbg_item_y = -1;
    for (i = 0; i < cur()->nitem; i++) {
        if (!item_taken[room][i]) {
            dbg_item_x = cur()->items[i].x;
            dbg_item_y = cur()->items[i].y;
            break;
        }
    }
}

/* teto/chao solidos em bloco (mesmo padrao de draw_tile) */
static void draw_solid_row(int ty, int gap)
{
    int tx, y = ty * 8;
    unsigned char tc = theme_col[cur()->theme];
    lrect(0, y, 256, 8, tc);
    lrect(0, y + 3, 256, 1, COL_BG);
    lrect(0, y + 7, 256, 1, COL_BG);
    for (tx = 0; tx < 32; tx++) {
        lrect(tx * 8 + ((ty & 1) ? 2 : 5), y, 1, 3, COL_BG);
        lrect(tx * 8 + ((ty & 1) ? 6 : 3), y + 4, 1, 3, COL_BG);
    }
    if (gap <= 27)
        lrect(gap * 8, y, 32, 8, COL_BG);
}

static void draw_room_full(void)
{
    int tx, i;
    unsigned char tc = theme_col[cur()->theme];
    rect_fill(0, ROOM_Y, SCR_W, ROOM_H, COL_BG);
    for (i = 0; i < cur()->ndecor; i++)
        draw_decor_one(cur()->decors[i].x, cur()->decors[i].y,
                       cur()->decors[i].type);
    if (room == BED_ROOM)
        draw_bed();
    if (room == START_ROOM)
        draw_bath();
    draw_rope();
    draw_solid_row(0, cur()->top_gap);
    draw_solid_row(19, cur()->bot_gap);
    for (i = 0; i < cur()->nplat; i++) {
        const struct plat *p = &cur()->plats[i];
        if (p->type == 2) {             /* plataforma em bloco */
            lrect(p->x * 8, p->y * 8, p->len * 8, 3, tc);
            lrect(p->x * 8, p->y * 8, p->len * 8, 1, COL_FG);
            for (tx = 0; tx < p->len; tx++)
                lrect((p->x + tx) * 8 + 3, p->y * 8 + 3, 2, 3, tc);
        } else {
            for (tx = 0; tx < p->len; tx++)
                draw_tile(p->x + tx, p->y);
        }
    }
    for (i = 0; i < cur()->nitem; i++)
        if (!item_taken[room][i])
            draw_item_one(cur()->items[i].x, cur()->items[i].y,
                          cur()->items[i].type);
    draw_name_bar();
    hud_dirty = 1;
    willy_drawn = 0;
}

static void load_room(int new_room)
{
    room = new_room;
    build_tiles();
    setup_guards();
    if (!room_seen[room]) {
        room_seen[room] = 1;
        rooms_seen++;
        if (game_state == 1)
            add_score(25);
    }
    draw_room_full();
    sfx_start(4);
}

static int tile_at(int ux, int uy)
{
    int tx, ty;
    if (ux < 0 || uy < 0)
        return 0;
    tx = ux >> 3;
    ty = uy >> 3;
    if (tx > 31 || ty > 19)
        return 0;
    return tiles[ty][tx];
}

/* tipo do tile sob os pes (amostra 3 pontos), 0 se nenhum */
static int ground_tile(void)
{
    int feet = willy_y + WILLY_H;
    int t;
    t = tile_at(willy_x + 2, feet);
    if (t) return t;
    t = tile_at(willy_x + WILLY_W / 2, feet);
    if (t) return t;
    return tile_at(willy_x + WILLY_W - 3, feet);
}

static int overlap(int ax, int ay, int aw, int ah,
                   int bx, int by, int bw, int bh)
{
    if (ax + aw <= bx) return 0;
    if (bx + bw <= ax) return 0;
    if (ay + ah <= by) return 0;
    if (by + bh <= ay) return 0;
    return 1;
}

static void start_death(void)
{
    if (game_state != 1)
        return;
    game_state = 2;
    state_timer = 50;
    deaths++;
    sfx_start(5);
}

static void respawn(void)
{
    lives--;
    hud_dirty = 1;
    if (lives <= 0) {
        game_state = 3;
        sfx_start(7);
        return;
    }
    willy_fx = safe_fx;
    willy_fy = safe_fy;
    vx = 0;
    willy_vy = 0;
    on_rope = 0;
    grounded = 0;
    fall_grace = 1;
    invuln = 100;
    apex_y = (safe_fy >> 4) + WILLY_H;
    load_room(safe_room);
    game_state = 1;
}

/* transicao entre salas da grade 8x5 */
static int try_transition(void)
{
    int row = room / 8, col = room % 8;
    if (willy_x < -10 && col > 0) {
        willy_fx = 246 << 4;
        load_room(room - 1);
        return 1;
    }
    if (willy_x > 254 && col < 7) {
        willy_fx = (-2) << 4;
        load_room(room + 1);
        return 1;
    }
    if (willy_y < -14 && row > 0) {
        willy_fy = 138 << 4;
        apex_y += ROOM_H;
        load_room(room - 8);
        return 1;
    }
    if (willy_y > ROOM_H + 2 && row < 4) {
        willy_fy = (-12) << 4;
        apex_y -= ROOM_H;
        load_room(room + 8);
        return 1;
    }
    return 0;
}

static void update_guards(void)
{
    int i;
    for (i = 0; i < nguards_rt; i++) {
        struct guard_rt *g = &guards[i];
        const struct guard *d = g->def;
        if (d->type == 8 && items_got >= ITEM_TOTAL)
            continue;                   /* Maria sai da frente */
        if (d->x2 != d->x) {
            g->fx += g->dir * d->speed;
            if (g->fx >= (d->x2 << 4)) {
                g->fx = d->x2 << 4;
                g->dir = -1;
            }
            if (g->fx <= (d->x << 4)) {
                g->fx = d->x << 4;
                g->dir = 1;
            }
        } else {
            g->fy += g->dir * d->speed;
            if (g->fy >= (d->y2 << 4)) {
                g->fy = d->y2 << 4;
                g->dir = -1;
            }
            if (g->fy <= (d->y << 4)) {
                g->fy = d->y << 4;
                g->dir = 1;
            }
        }
    }
    if (nguards_rt) {
        dbg_guard_x = guards[0].fx >> 4;
        dbg_guard_y = guards[0].fy >> 4;
    }
}

static void update_willy(int input)
{
    int jump_pressed = (input & (MOVE_UP | MOVE_FIRE)) &&
                       !(prev_input & (MOVE_UP | MOVE_FIRE));
    int dir = 0;
    if (input & MOVE_LEFT) dir = -1;
    if (input & MOVE_RIGHT) dir = 1;
    if (dir)
        facing = dir;

    /* corda: agarrar com cima/baixo encostado nela */
    if (!on_rope && cur()->rope <= 31 &&
        (input & (MOVE_UP | MOVE_DOWN))) {
        int rx = cur()->rope * 8 + 4;
        int cx = willy_x + WILLY_W / 2;
        if (iabs(cx - rx) <= 7 && willy_y > 4 && willy_y < 140) {
            on_rope = 1;
            grounded = 0;
            willy_fx = (rx - WILLY_W / 2) << 4;
            vx = 0;
            willy_vy = 0;
            jump_pressed = 0;   /* o cima que agarra nao solta */
            dir = 0;
        }
    }
    if (on_rope) {
        if (jump_pressed || dir) {
            on_rope = 0;
            vx = dir * WALK_SPEED;
            willy_vy = jump_pressed ? -JUMP_VY * 3 / 4 : 0;
            apex_y = willy_y + WILLY_H;
            if (jump_pressed)
                sfx_start(1);
        } else {
            if (input & MOVE_UP)
                willy_fy -= 20;
            if (input & MOVE_DOWN)
                willy_fy += 20;
            if (willy_fy < 2 << 4)
                willy_fy = 2 << 4;
            if (willy_fy > 136 << 4) {
                willy_fy = 136 << 4;
                if (ground_tile()) {
                    on_rope = 0;
                    grounded = 1;
                }
            }
            willy_x = willy_fx >> 4;
            willy_y = willy_fy >> 4;
            return;
        }
    }

    if (grounded) {
        ground_type = ground_tile();
        if (!ground_type) {
            grounded = 0;
            apex_y = willy_y + WILLY_H;
            willy_vy = 0;
        } else {
            vx = dir * WALK_SPEED;
            if (ground_type == 3)
                vx -= 15;               /* esteira p/ esquerda */
            if (ground_type == 4)
                vx += 15;               /* esteira p/ direita */
            if (ground_type == 5) {     /* piso fragil cede */
                int tx, ty = (willy_y + WILLY_H) >> 3;
                for (tx = (willy_x + 2) >> 3;
                     tx <= (willy_x + WILLY_W - 3) >> 3; tx++) {
                    if (tx >= 0 && tx < 32 &&
                        tiles[ty][tx] == 5 &&
                        crumble_hp[ty][tx] > 0) {
                        crumble_hp[ty][tx] -= 2;
                        if (crumble_hp[ty][tx] <= 0) {
                            tiles[ty][tx] = 0;
                            draw_tile(tx, ty);
                        } else if ((crumble_hp[ty][tx] & 15) == 0) {
                            draw_tile(tx, ty);
                        }
                    }
                }
            }
            if (jump_pressed) {
                grounded = 0;
                willy_vy = -JUMP_VY;
                apex_y = willy_y + WILLY_H;
                sfx_start(1);
            }
        }
    }
    if (!grounded) {
        willy_vy += GRAVITY;
        if (willy_vy > 72)
            willy_vy = 72;
        if (willy_y + WILLY_H < apex_y)
            apex_y = willy_y + WILLY_H;
    } else {
        willy_vy = 0;
    }

    /* movimento horizontal com colisao em tiles solidos */
    {
        int prev_feet = willy_y + WILLY_H;
        willy_fx += vx;
        willy_x = willy_fx >> 4;
        if (vx && grounded) {           /* sobe degrau de escada */
            int edge = vx > 0 ? willy_x + WILLY_W - 1 : willy_x;
            if (tile_at(edge, willy_y + WILLY_H - 4) == 7) {
                int top = ((willy_y + WILLY_H - 4) >> 3) << 3;
                willy_fy = (top - WILLY_H) << 4;
                willy_y = willy_fy >> 4;
            }
        }
        if (vx) {
            int edge = vx > 0 ? willy_x + WILLY_W - 1 : willy_x;
            int ty;
            for (ty = willy_y + 2; ty < willy_y + WILLY_H - 2;
                 ty += 6) {
                if (tile_at(edge, ty) == 1) {
                    if (vx > 0)
                        willy_fx = (((edge >> 3) << 3) - WILLY_W) << 4;
                    else
                        willy_fx = (((edge >> 3) + 1) << 3) << 4;
                    willy_x = willy_fx >> 4;
                    vx = 0;
                    break;
                }
            }
        }
        /* limites da mansao */
        if (room % 8 == 0 && willy_fx < 0)
            willy_fx = 0;
        if (room % 8 == 7 && willy_fx > (256 - WILLY_W) << 4)
            willy_fx = (256 - WILLY_W) << 4;
        willy_x = willy_fx >> 4;

        /* movimento vertical */
        willy_fy += willy_vy;
        willy_y = willy_fy >> 4;
        if (willy_vy < 0) {             /* cabeca no teto solido */
            if (tile_at(willy_x + 3, willy_y) == 1 ||
                tile_at(willy_x + WILLY_W - 4, willy_y) == 1) {
                willy_fy = (((willy_y >> 3) + 1) << 3) << 4;
                willy_y = willy_fy >> 4;
                willy_vy = 0;
            }
        } else if (!grounded) {         /* pouso */
            int feet = willy_y + WILLY_H;
            int ty = feet >> 3;
            int top = ty << 3;
            if (prev_feet <= top + 3 && feet >= top) {
                int t = ground_tile();
                if (t) {
                    int fall = feet - apex_y;
                    willy_fy = (top - WILLY_H) << 4;
                    willy_y = willy_fy >> 4;
                    willy_vy = 0;
                    grounded = 1;
                    ground_type = t;
                    if (fall > FALL_DEATH && !fall_grace) {
                        start_death();
                        return;
                    }
                    fall_grace = 0;
                    if (fall > 40)
                        sfx_start(2);
                }
            }
        }
        if (grounded) {                 /* acompanha degraus */
            int t = ground_tile();
            if (t == 7) {
                int ty = (willy_y + WILLY_H) >> 3;
                willy_fy = ((ty << 3) - WILLY_H) << 4;
                willy_y = willy_fy >> 4;
            }
        }
    }
    if (vx && grounded)
        walk_frame = frame_no >> 2;
    /* ponto seguro p/ renascer */
    if (grounded && ground_type != 3 && ground_type != 4 &&
        ground_type != 5 && ground_type != 6) {
        safe_room = room;
        safe_fx = willy_fx;
        safe_fy = willy_fy;
    }
}

static void check_contacts(void)
{
    int i;
    /* perigo sob os pes / no corpo */
    if (ground_tile() == 6 ||
        tile_at(willy_x + WILLY_W / 2, willy_y + WILLY_H - 2) == 6) {
        start_death();
        return;
    }
    /* guardioes */
    if (invuln <= 0) {
        for (i = 0; i < nguards_rt; i++) {
            const struct guard *d = guards[i].def;
            if (d->type == 8 && items_got >= ITEM_TOTAL)
                continue;
            if (overlap(willy_x + 2, willy_y + 2,
                        WILLY_W - 4, WILLY_H - 3,
                        (guards[i].fx >> 4) + 2,
                        (guards[i].fy >> 4) + 2,
                        GUARD_W - 4, GUARD_H - 3)) {
                start_death();
                return;
            }
        }
    }
    /* itens */
    for (i = 0; i < cur()->nitem; i++) {
        if (item_taken[room][i])
            continue;
        if (overlap(willy_x, willy_y, WILLY_W, WILLY_H,
                    cur()->items[i].x, cur()->items[i].y, 8, 10)) {
            item_taken[room][i] = 1;
            items_got++;
            add_score(100);
            sfx_start(3);
            restore_box(cur()->items[i].x, cur()->items[i].y, 8, 10);
            dbg_item_x = -1;            /* proximo item da sala */
            dbg_item_y = -1;
            {
                int j;
                for (j = 0; j < cur()->nitem; j++) {
                    if (!item_taken[room][j]) {
                        dbg_item_x = cur()->items[j].x;
                        dbg_item_y = cur()->items[j].y;
                        break;
                    }
                }
            }
            if (room == BED_ROOM && items_got >= ITEM_TOTAL)
                draw_room_full();       /* Maria sai da frente */
        }
    }
    /* cama: venceu */
    if (room == BED_ROOM && items_got >= ITEM_TOTAL &&
        overlap(willy_x, willy_y, WILLY_W, WILLY_H, 8, 128, 48, 24)) {
        game_state = 4;
        add_score((CLOCK_END - time_min) * 10);
        sfx_start(6);
    }
}

static void update_step(int input)
{
    if (invuln > 0)
        invuln--;
    if (game_state == 2) {
        if (--state_timer <= 0)
            respawn();
        prev_input = input;
        return;
    }
    if (game_state != 1) {
        prev_input = input;
        return;
    }
    if (dbg_warp >= 0 && dbg_warp < ROOM_COUNT) {
        int wr = dbg_warp;
        dbg_warp = -1;
        willy_fx = 56 << 4;
        willy_fy = 136 << 4;
        vx = 0;
        willy_vy = 0;
        on_rope = 0;
        grounded = 0;
        fall_grace = 1;
        apex_y = 152;
        load_room(wr);
    }
    update_willy(input);
    if (game_state == 1)
        try_transition();
    willy_x = willy_fx >> 4;
    willy_y = willy_fy >> 4;
    update_guards();
    if (game_state == 1)
        check_contacts();
    /* relogio: 1 minuto a cada 2 s; meia-noite encerra */
    if (++clock_frames >= 60) {
        clock_frames = 0;
        time_min++;
        hud_dirty = 1;
        if (time_min >= CLOCK_END && game_state == 1) {
            game_state = 3;
            sfx_start(7);
        }
    }
    prev_input = input;
}

/* desenho incremental por quadro */
static void render(void)
{
    int i;
    item_blink = (frame_no >> 3) & 1;
    if (willy_drawn)
        restore_box(prev_wx, prev_wy, WILLY_W, WILLY_H);
    for (i = 0; i < nguards_rt; i++) {
        if (guards[i].drawn) {
            restore_box(guards[i].px, guards[i].py - 1,
                        GUARD_W, GUARD_H + 1);
            guards[i].drawn = 0;
        }
    }
    /* esteiras animadas: redesenha so os tiles de esteira */
    if ((frame_no & 3) == 0) {
        int ci;
        for (ci = 0; ci < nconv; ci++)
            if (tiles[conv_ty[ci]][conv_tx[ci]])
                draw_tile(conv_tx[ci], conv_ty[ci]);
    }
    /* itens piscando */
    if ((frame_no & 7) == 0) {
        for (i = 0; i < cur()->nitem; i++)
            if (!item_taken[room][i])
                draw_item_one(cur()->items[i].x, cur()->items[i].y,
                              cur()->items[i].type);
    }
    for (i = 0; i < nguards_rt; i++) {
        const struct guard *d = guards[i].def;
        if (d->type == 8 && items_got >= ITEM_TOTAL) {
            draw_guard_one(116, 138, 8, -1);    /* Maria ao lado */
            continue;
        }
        guards[i].px = guards[i].fx >> 4;
        guards[i].py = guards[i].fy >> 4;
        draw_guard_one(guards[i].px, guards[i].py, d->type,
                       guards[i].dir);
        guards[i].drawn = 1;
    }
    if (game_state != 2) {
        draw_willy();
        prev_wx = willy_x;
        prev_wy = willy_y;
        willy_drawn = 1;
    } else {
        willy_drawn = 0;
    }
    if (hud_dirty)
        draw_hud();
}

/* ---------------- partida, titulo e fim ---------------- */

static void setup_game(void)
{
    score = 0;
    lives = 7;
    items_got = 0;
    deaths = 0;
    rooms_seen = 0;
    time_min = CLOCK_START;
    clock_frames = 0;
    memset(item_taken, 0, sizeof(item_taken));
    memset(room_seen, 0, sizeof(room_seen));
    willy_fx = 56 << 4;
    willy_fy = 136 << 4;
    willy_x = 56;
    willy_y = 136;
    vx = 0;
    willy_vy = 0;
    facing = 1;
    grounded = 0;
    on_rope = 0;
    invuln = 60;
    fall_grace = 1;
    apex_y = 152;
    prev_input = 0;
    safe_room = START_ROOM;
    safe_fx = willy_fx;
    safe_fy = willy_fy;
    game_state = 1;
    clear_screen();
    load_room(START_ROOM);
    draw_hud();
    mirror_score();
}

static void play_game(void)
{
    unsigned int last_ticks;
    setup_game();
    last_ticks = ticks;
    while (game_state == 1 || game_state == 2) {
        int input, dt, step;
        unsigned int now = ticks;
        dt = (int)((now - last_ticks + 6U) / 12U);
        last_ticks = now;
        if (dt < 1) dt = 1;
        if (dt > 4) dt = 4;
        frame_no++;
        input = read_input();
        for (step = 0; step < dt; step++)
            update_step(input);
        render();
        sfx_tick(dt, 0);
        frame_wait();
    }
}

/* melodia original do titulo (canal B), notas como periodos AY */
static const int tune_notes[32] = {
    191, 152, 127, 152, 191, 228, 191, 152,
    127, 152, 191, 191, 152, 152, 0, 0,
    191, 152, 127, 95, 127, 152, 191, 228,
    255, 228, 191, 152, 191, 0, 0, 0
};
static void tune_tick(void)
{
    int n = tune_notes[(frame_no >> 3) & 31];
    if (n)
        ay_tone(1, n, 7);
    else
        ay_tone(1, 0, 0);
}

static void draw_mansion(void)
{
    /* silhueta propria da mansao na tela de titulo */
    int bx = SCR_W / 2 - SCR_W / 4, bw = SCR_W / 2;
    int i, j;
    rect_fill(bx, 78, bw, 62, COL_FG);
    rect_fill(bx + 4, 82, bw - 8, 54, COL_BG);
    rect_fill(bx - 6, 70, bw + 12, 8, COL_DAN);         /* telhado */
    rect_fill(bx + bw / 2 - 4, 58, 8, 12, COL_DAN);     /* chamine */
    rect_fill(bx - 14, 84, 10, 56, COL_FG);             /* torres */
    rect_fill(bx + bw + 4, 84, 10, 56, COL_FG);
    rect_fill(bx - 16, 76, 14, 8, COL_DAN);
    rect_fill(bx + bw + 2, 76, 14, 8, COL_DAN);
    for (j = 0; j < 3; j++)
        for (i = 0; i < 5; i++)
            rect_fill(bx + 10 + i * (bw - 20) / 4, 88 + j * 16,
                      6, 9, ((i + j) & 1) ? COL_ITEM : COL_ACC);
    rect_fill(bx + bw / 2 - 6, 116, 12, 24, COL_DAN);   /* porta */
    rect_fill(0, 140, SCR_W, 2, COL_ACC);
}

static void draw_title(void)
{
    game_state = 0;
    room = START_ROOM;
    clear_screen();
    draw_text_c(8, "JET SET", COL_FG, TITLE_SCALE);
    draw_text_c(10 + 6 * TITLE_SCALE, "WILLY", COL_DAN,
                TITLE_SCALE);
    draw_mansion();
    draw_text_c(156, "RECOLHA OS ITENS E DURMA ATE 24H",
                COL_TEXT, 1);
    draw_text_c(166, "O/P ANDA - Q PULA - A CORDA", COL_TEXT, 1);
    draw_text_c(176, "REQUER ROM B + PL48 48K", COL_DAN, 1);
    draw_text_c(185, "DR MARCELO COELHO SILVA", COL_ACC, 1);
}

static void wait_fire(int y, const char *prompt, int music)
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
        if (music)
            tune_tick();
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
    wait_fire(146, "M TECLADO - FOGO JOYSTICK", 1);
    control_joystick_mode = input_fire_joy && !input_fire_key;
    ay_tone(1, 0, 0);
    sound_off();
}

static void end_screen(void)
{
    int bw = SCR_W * 3 / 4, bx = (SCR_W - bw) / 2;
    rect_fill(bx, 48, bw, 88, COL_BG);
    rect_fill(bx, 48, bw, 1, COL_FG);
    rect_fill(bx, 135, bw, 1, COL_FG);
    if (game_state == 4) {
        draw_text_c(56, "BOA NOITE!", COL_FG, 2);
        draw_text_c(74, "WILLY DORMIU A TEMPO", COL_TEXT, 1);
    } else if (time_min >= CLOCK_END) {
        draw_text_c(56, "MEIA-NOITE!", COL_FG, 2);
        draw_text_c(74, "A GOVERNANTA VENCEU", COL_TEXT, 1);
    } else {
        draw_text_c(56, "FIM DE JOGO", COL_FG, 2);
        draw_text_c(74, "SEM VIDAS RESTANTES", COL_TEXT, 1);
    }
    draw_text(bx + 12, 88, "PONTOS", COL_TEXT, 1);
    draw_num(bx + 40, 88, score, 6, COL_FG);
    draw_text(bx + 12, 98, "ITENS", COL_TEXT, 1);
    draw_num(bx + 36, 98, items_got, 2, COL_FG);
    draw_text(bx + 46, 98, "/", COL_TEXT, 1);
    draw_num(bx + 50, 98, ITEM_TOTAL, 2, COL_FG);
    draw_text(bx + 12, 108, "SALAS", COL_TEXT, 1);
    draw_num(bx + 36, 108, rooms_seen, 2, COL_FG);
    draw_text(bx + 46, 108, "/40", COL_TEXT, 1);
    if (score >= hi_score && score > 0)
        draw_text_c(118, "NOVO RECORDE!", COL_DAN, 1);
    wait_fire(126, "FOGO VOLTA", game_state == 4);
    ay_tone(1, 0, 0);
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


/* prova de RAM da PL48 acima de 0x7F00 (abaixo da janela de
 * VRAM em 0x8000): sem a expansao o jogo nem carrega inteiro,
 * mas se carregar, avisa em vez de travar */
static int probe_pl48(void)
{
    volatile unsigned char *p = (volatile unsigned char *)0x7F00;
    volatile unsigned char *q = (volatile unsigned char *)0x7F80;
    unsigned char a = *p, b = *q;
    int ok;
    *p = 0xA5;
    *q = 0x5A;
    ok = (*p == 0xA5 && *q == 0x5A);
    *p = a;
    *q = b;
    return ok;
}

int main(void)
{
    hi_score = 0;
    dbg_warp = -1;
    __asm__("\tdi\n");
    gaming_mode_init();
    z80_outp(0x80, VIDEO_PORT);     /* RG6 0x9E ou CG6 0x98 */
    ay_init();
    *(unsigned char *)0x0038 = 0xC3;
    *(unsigned int *)0x0039 = (unsigned int)tick_isr;
    ticks = 0;
    next_frame = 0;
    pl48_ok = probe_pl48();
    __asm__("\tei\n");
    if (!pl48_ok) {
        clear_screen();
        draw_text_c(70, "REQUER ROM B + PL48", COL_DAN, 2);
        draw_text_c(92, "48K DE RAM", COL_FG, 2);
        for (;;)
            frame_wait();
    }
    for (;;) {
        title_screen();
        play_game();
        if (score > hi_score)
            hi_score = score;
        mirror_score();
        sound_off();
        end_screen();
    }
    return 0;
}
