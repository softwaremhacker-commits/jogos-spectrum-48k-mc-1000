/*
 * KNIGHT LORE MC-1000 - conversao homebrew para o CCE MC-1000
 * ------------------------------------------------------------
 * Recriacao ORIGINAL, escrita do zero em C (z88dk, alvo +mc1000),
 * das regras classicas do Knight Lore (Ultimate, ZX Spectrum
 * 48 KB, 1984): castelo isometrico estilo Filmation com dezenas
 * de salas, Sabreman que vira lobo a noite, objetos levados um a
 * um ao caldeirao do mago, blocos empurraveis e subiveis, ciclo
 * dia/noite e limite de dias. Nenhum codigo, desenho, som ou dado
 * do original foi copiado e nenhuma ROM foi usada: salas, sprites
 * (tools/gen_data.py) e sons sao proprios, feitos para o MC-1000.
 * Preparado pelo Dr. Marcelo Coelho Silva, advogado OAB-ES 28266.
 *
 * REQUISITO: ROM B + expansao PL48 (48 KB de RAM). O binario passa
 * de 16 KB e o buffer da sala estatica mora em $A000, na RAM da
 * PL48; sem a placa nao roda. Video RG6/HGR 256x192 (porta
 * $80=$9E, VRAM $8000), monocromatico como o original (uma cor
 * por sala la; aqui branco sobre preto com padroes). Fita
 * principal do modo de jogo (TLOAD) e reserva BASIC (LOAD+RUN).
 *
 * Motor no padrao do conjunto: desenho incremental (sala estatica
 * copiada do buffer da PL48, sprites por cima, sem apagar a tela),
 * matriz do teclado lida direto pelo AY-3-8910 reescrevendo o
 * reg7 a cada varredura, IRQ propria de 368 Hz so contando ticks,
 * pagina do modo de jogo reinicializada e placar espelhado.
 *
 * Controles isometricos: O=noroeste, P=sudeste, Q=nordeste,
 * A=sudoeste, M/espaco=pula (teclado, comecar por M); joystick 1
 * nas direcoes da tela e fogo pula (comecar pelo fogo). Pegar,
 * trocar e entregar objetos e automatico ao encostar.
 */

#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <arch/z80.h>

#include "sprites.h"
#include "rooms.h"
#include "room_base.h"

#define SCR_W 256
#define SCR_H 192
#define HUD_H 12
#define STATUS_Y 172
#define VIDEO_PORT 0x9E
#define STATIC_BUF ((unsigned char *)0xA000)  /* RAM da PL48 */

#define IN_NW 1
#define IN_SE 2
#define IN_NE 4
#define IN_SW 8
#define IN_JUMP 16

#define CYCLE_STEPS 2700        /* 90 s: metade dia, metade noite */
#define NIGHT_START 1350
#define BLOCK_H 12

static int iabs(int v) { return v < 0 ? -v : v; }

/* retangulo cheio em assembly, RG6 1 bit/pixel (padrao do
 * conjunto; o wrapper recorta antes) */
static void rect_asm(int x, int y, int w, int h, unsigned char c);
#asm
_rect_asm:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)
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

/* pixel direto na VRAM em assembly: a sala estatica usa
 * milhares, e em C cada um custava uma multiplicacao */
static void plot(int x, int y);
#asm
_plot:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+7)         ; x alto: fora de 0..255 nao desenha
    or a
    jr nz,pl_out
    ld a,(ix+5)         ; y alto
    or a
    jr nz,pl_out
    ld a,(ix+4)         ; y
    cp 192
    jr nc,pl_out
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl           ; y*32
    ld de,$8000
    add hl,de
    ld a,(ix+6)         ; x
    ld e,a
    and 7
    ld c,a
    ld b,0
    push hl
    ld hl,pl_mask
    add hl,bc
    ld a,(hl)
    pop hl
    ld (pl_m),a
    ld a,e
    srl a
    srl a
    srl a
    ld e,a
    ld d,0
    add hl,de
    ld a,(pl_m)
    or (hl)
    ld (hl),a
pl_out:
    pop ix
    ret
pl_mask: db $80,$40,$20,$10,$08,$04,$02,$01
pl_m: db 0
#endasm

/* copia e preenchimento de blocos em assembly (LDIR): o
 * memcpy/memset da biblioteca custava demais nos 5 KB da sala */
static void copy_asm(unsigned char *dst, const unsigned char *src,
                     unsigned int n);
#asm
_copy_asm:
    push ix
    ld ix,0
    add ix,sp
    ld c,(ix+4)
    ld b,(ix+5)         ; n
    ld l,(ix+6)
    ld h,(ix+7)         ; src
    ld e,(ix+8)
    ld d,(ix+9)         ; dst
    ldir
    pop ix
    ret
#endasm

static void fill_asm(unsigned char *dst, unsigned char val,
                     unsigned int n);
#asm
_fill_asm:
    push ix
    ld ix,0
    add ix,sp
    ld c,(ix+4)
    ld b,(ix+5)         ; n
    ld a,(ix+6)         ; val
    ld l,(ix+8)
    ld h,(ix+9)         ; dst
    ld (hl),a
    ld e,l
    ld d,h
    inc de
    dec bc
    ldir
    pop ix
    ret
#endasm

/* restaura uma caixa da sala estatica (buffer $A000) para a
 * VRAM: apaga o sprite do frame anterior sem copiar a tela */
static void restore_box(int x, int y, int w, int h);
#asm
_restore_box:
    push ix
    ld ix,0
    add ix,sp
    ld l,(ix+10)
    ld h,(ix+11)        ; x
    ld e,(ix+6)
    ld d,(ix+7)         ; w
    bit 7,h
    jr z,rb_xok
    add hl,de           ; w += x (x<0)
    ex de,hl
    ld hl,0
rb_xok:
    ld (rb_x),hl
    ld (rb_w),de
    ld l,(ix+8)
    ld h,(ix+9)         ; y
    ld e,(ix+4)
    ld d,(ix+5)         ; h
    ld a,h
    or a
    jr nz,rb_yneg
    ld a,l
    cp 12
    jr nc,rb_yok
rb_yneg:
    ld a,12
    sub l
    ld c,a
    ld b,0
    ex de,hl
    or a
    sbc hl,bc           ; h -= 12-y
    ex de,hl
    ld hl,12
rb_yok:
    ld (rb_y),hl
    ld (rb_h),de
    ; recorta direita e baixo
    ld hl,(rb_x)
    ld de,(rb_w)
    add hl,de
    ld de,256
    or a
    sbc hl,de
    jr c,rb_rok
    jr z,rb_rok
    ld hl,(rb_w)
    ld de,(rb_x)
    ld bc,256
    ex de,hl
    or a
    sbc hl,de
    ld (rb_w),hl
rb_rok:
    ld hl,(rb_y)
    ld de,(rb_h)
    add hl,de
    ld de,172
    or a
    sbc hl,de
    jr c,rb_bok
    jr z,rb_bok
    ld hl,172
    ld de,(rb_y)
    or a
    sbc hl,de
    ld (rb_h),hl
rb_bok:
    ld hl,(rb_w)
    ld a,h
    or l
    jp z,rb_out
    bit 7,h
    jp nz,rb_out
    ld hl,(rb_h)
    ld a,h
    or l
    jp z,rb_out
    bit 7,h
    jp nz,rb_out
    ; byte0 = x>>3, nbytes = ((x+w-1)>>3)-byte0+1
    ld a,(rb_x)
    srl a
    srl a
    srl a
    ld (rb_b0),a
    ld hl,(rb_x)
    ld de,(rb_w)
    add hl,de
    dec hl
    ld a,l
    srl a
    srl a
    srl a
    ld b,a
    ld a,(rb_b0)
    ld c,a
    ld a,b
    sub c
    inc a
    ld (rb_nb),a
    ; src = $A000 + y*32 + byte0 ; dst = $8000 + y*32 + byte0
    ld a,(rb_y)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld a,(rb_b0)
    ld e,a
    ld d,0
    add hl,de
    ld de,$A000
    add hl,de
    ld (rb_src),hl
    ld de,-$2000
    add hl,de
    ld (rb_dst),hl
rb_row:
    ld hl,(rb_src)
    ld de,(rb_dst)
    ld a,(rb_nb)
    ld c,a
    ld b,0
    push bc
    ldir
    pop bc
    ld hl,(rb_src)
    ld de,32
    add hl,de
    ld (rb_src),hl
    ld hl,(rb_dst)
    ld de,32
    add hl,de
    ld (rb_dst),hl
    ld hl,(rb_h)
    dec hl
    ld (rb_h),hl
    ld a,h
    or l
    jr nz,rb_row
rb_out:
    pop ix
    ret
rb_x: dw 0
rb_y: dw 0
rb_w: dw 0
rb_h: dw 0
rb_src: dw 0
rb_dst: dw 0
rb_b0: db 0
rb_nb: db 0
#endasm

static void clear_screen(void)
{
    fill_asm((unsigned char *)0x8000, 0x00, 6144);
}

/* sprite empacotado mascara+dados, com espelho opcional.
 * Em assembly: em C dominava o tempo de frame no sccz80. */
static void blit(int x, int y, const unsigned char *spr, int mirror);
#asm
_blit:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)
    ld (bl_mirror),a
    ld l,(ix+6)
    ld h,(ix+7)
    ld (bl_spr),hl
    ld e,(ix+8)
    ld d,(ix+9)
    ld (bl_y),de
    ld e,(ix+10)
    ld d,(ix+11)
    ld (bl_x),de
    inc hl              ; pula largura
    ld a,(hl)
    ld (bl_h),a
    inc hl
    ld a,(hl)
    ld (bl_wb),a
    inc hl
    ld (bl_p),hl
    ; bx = x >> 3 (aritmetico), shift = x - bx*8
    ld hl,(bl_x)
    sra h
    rr l
    sra h
    rr l
    sra h
    rr l
    ld (bl_bx),hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,(bl_x)
    ex de,hl
    or a
    sbc hl,de
    ld a,l
    ld (bl_shift),a
    xor a
    ld (bl_r),a
bl_row:
    ld a,(bl_r)
    ld b,a
    ld a,(bl_h)
    cp b
    jp z,bl_done
    ; yy = y + r, recorta 0..191
    ld hl,(bl_y)
    ld a,(bl_r)
    ld e,a
    ld d,0
    add hl,de
    ld (bl_yy),hl
    ld a,h
    or a
    jp nz,bl_next
    ld a,l
    cp 192
    jp nc,bl_next
    ; zera m[5] e d[5]
    ld hl,bl_m
    ld b,10
    xor a
bl_zero:
    ld (hl),a
    inc hl
    djnz bl_zero
    xor a
    ld (bl_i),a
bl_col:
    ld a,(bl_i)
    ld b,a
    ld a,(bl_wb)
    cp b
    jp z,bl_apply
    ; src = mirror ? wb-1-i : i
    ld a,(bl_mirror)
    or a
    jr z,bl_src_ok
    ld a,(bl_wb)
    dec a
    sub b
    ld b,a
bl_src_ok:
    ld a,b
    ld (bl_src),a
    ld hl,(bl_p)
    ld e,a
    ld d,0
    add hl,de
    ld a,(hl)
    ld (bl_sm),a
    ld a,(bl_wb)
    ld e,a
    add hl,de
    ld a,(hl)
    ld (bl_sd),a
    ld a,(bl_mirror)
    or a
    jr z,bl_shift_it
    ld a,(bl_sm)
    call bl_rev8
    ld (bl_sm),a
    ld a,(bl_sd)
    call bl_rev8
    ld (bl_sd),a
bl_shift_it:
    ; m[i] |= sm >> shift ; d[i] |= sd >> shift
    ld a,(bl_sm)
    ld b,a
    ld a,(bl_shift)
    or a
    jr z,bl_rdone
    ld c,a
bl_rloop:
    srl b
    dec c
    jr nz,bl_rloop
bl_rdone:
    ld hl,bl_m
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,b
    or (hl)
    ld (hl),a
    ld a,(bl_sd)
    ld b,a
    ld a,(bl_shift)
    or a
    jr z,bl_rdone2
    ld c,a
bl_rloop2:
    srl b
    dec c
    jr nz,bl_rloop2
bl_rdone2:
    ld hl,bl_d
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,b
    or (hl)
    ld (hl),a
    ; parte que transborda: m[i+1] |= sm << (8-shift)
    ld a,(bl_shift)
    or a
    jr z,bl_col_next
    ld c,a
    ld a,8
    sub c
    ld c,a
    ld a,(bl_sm)
    ld b,a
bl_lloop:
    sla b
    dec c
    jr nz,bl_lloop
    ld hl,bl_m+1
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,b
    or (hl)
    ld (hl),a
    ld a,(bl_shift)
    ld c,a
    ld a,8
    sub c
    ld c,a
    ld a,(bl_sd)
    ld b,a
bl_lloop2:
    sla b
    dec c
    jr nz,bl_lloop2
    ld hl,bl_d+1
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,b
    or (hl)
    ld (hl),a
bl_col_next:
    ld a,(bl_i)
    inc a
    ld (bl_i),a
    jp bl_col
bl_apply:
    ; dst = $8000 + yy*32 + bx
    ld a,(bl_yy)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,$8000
    add hl,de
    ld de,(bl_bx)
    add hl,de
    ld (bl_dst),hl
    xor a
    ld (bl_i),a
bl_apply_loop:
    ld a,(bl_i)
    ld b,a
    ld a,(bl_wb)
    cp b
    jr c,bl_next
    ; xx = bx + i em 0..31?
    ld hl,(bl_bx)
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,h
    or a
    jr nz,bl_apply_next
    ld a,l
    cp 32
    jr nc,bl_apply_next
    ld hl,bl_m
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,(hl)
    cpl
    ld (bl_tmp),a
    ld hl,bl_d
    add hl,de
    ld a,(hl)
    ld (bl_tmp2),a
    ld hl,(bl_dst)
    ld a,(bl_i)
    ld e,a
    ld d,0
    add hl,de
    ld a,(bl_tmp)
    and (hl)
    ld b,a
    ld a,(bl_tmp2)
    or b
    ld (hl),a
bl_apply_next:
    ld a,(bl_i)
    inc a
    ld (bl_i),a
    jr bl_apply_loop
bl_next:
    ld hl,(bl_p)
    ld a,(bl_wb)
    add a,a
    ld e,a
    ld d,0
    add hl,de
    ld (bl_p),hl
    ld a,(bl_r)
    inc a
    ld (bl_r),a
    jp bl_row
bl_done:
    pop ix
    ret
bl_rev8:
    push bc
    ld b,8
    ld c,0
bl_rev_loop:
    sla c
    rra
    jr nc,bl_rev_skip
    set 0,c
bl_rev_skip:
    djnz bl_rev_loop
    ld a,c
    pop bc
    ret
bl_x: dw 0
bl_y: dw 0
bl_yy: dw 0
bl_bx: dw 0
bl_spr: dw 0
bl_p: dw 0
bl_dst: dw 0
bl_h: db 0
bl_wb: db 0
bl_r: db 0
bl_i: db 0
bl_src: db 0
bl_sm: db 0
bl_sd: db 0
bl_shift: db 0
bl_mirror: db 0
bl_tmp: db 0
bl_tmp2: db 0
bl_m: ds 5
bl_d: ds 5
#endasm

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

/* ---------------- som (AY-3-8910) ----------------
 * Canal A: efeitos. Canal B: musica dia/noite. Ruido no C.
 * Mixer 0x5C: IOA saida, IOB entrada (matriz), tons A/B ligados. */
#define AY_MIXER 0x5C

static int sfx_frames;
static int sfx_kind;    /* 1 pulo 2 pegar 3 entregar 4 morte
                           5 transforma 6 porta 7 vitoria 8 empurrar */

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

static const unsigned char sfx_len[9] = { 0,8,10,24,40,50,12,70,10 };
static const int sfx_base[9] = { 0,420,300,200,700,180,500,0,0 };
static const signed char sfx_slope[9] = { 0,-40,-22,-6,14,0,18,0,0 };
static const unsigned char sfx_vol[9] = { 0,9,10,11,12,11,8,11,0 };

static void sfx_start(int kind)
{
    sfx_kind = kind;
    sfx_frames = sfx_len[kind];
}

static int music_t;
int is_wolf;             /* definido adiante, usado aqui */
static const int music_day[16] = {
    255,191,152,191, 127,152,191,255, 191,152,127,152, 191,255,0,255
};
static const int music_night[16] = {
    382,0,340,382, 255,0,286,340, 382,0,510,382, 340,0,382,0
};

static void sfx_tick(int dt, int music_on)
{
    if (sfx_frames > 0) {
        sfx_frames -= dt;
        if (sfx_frames <= 0) {
            ay_tone(0, 0, 0);
            ay_noise(16, 0);
        } else if (sfx_kind == 3 || sfx_kind == 7) {
            static const int notes[6] = { 255, 191, 152, 127, 95, 76 };
            int idx = (sfx_len[sfx_kind] - sfx_frames) *
                      6 / sfx_len[sfx_kind];
            if (idx > 5) idx = 5;
            ay_tone(0, notes[idx], 11);
        } else if (sfx_kind == 5) {     /* uivo/sino: sobe e desce */
            int f = sfx_frames;
            int per = f > 25 ? 320 - (50 - f) * 6 : 170 + (25 - f) * 6;
            ay_tone(0, per, 11);
        } else if (sfx_kind == 8) {     /* empurrar: ruido */
            ay_noise(20, 9);
        } else {
            ay_tone(0, sfx_base[sfx_kind] +
                    sfx_slope[sfx_kind] * sfx_frames,
                    sfx_vol[sfx_kind]);
            if (sfx_kind == 4)
                ay_noise(10, 8);
        }
    }
    if (music_on) {
        music_t += dt;
        if (music_t >= 11) {
            static int step;
            int per;
            music_t = 0;
            step = (step + 1) & 15;
            per = is_wolf ? music_night[step] : music_day[step];
            ay_tone(1, per, per ? 5 : 0);
        }
    }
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
    input_fire_joy = (y1 & 0x20) != 0;
    input_fire_key = 0;
    if (scan_line(0xDF) & 0x02)        /* M */
        input_fire_key = 1;
    if (scan_line(0xEF) & 0x08)        /* espaco */
        input_fire_key = 1;
    if (control_joystick_mode) {
        if (y1 & 0x08) input |= IN_NW;  /* joystick esquerda */
        if (y1 & 0x10) input |= IN_SE;  /* joystick direita */
        if (y1 & 0x02) input |= IN_NE;  /* joystick cima */
        if (y1 & 0x04) input |= IN_SW;  /* joystick baixo */
        if (input_fire_joy) input |= IN_JUMP;
    } else {
        if (scan_line(0x7F) & 0x02) input |= IN_NW;     /* O */
        if (scan_line(0xFE) & 0x04) input |= IN_SE;     /* P */
        if (y1 & 0x04) input |= IN_NE;                  /* Q */
        if (y1 & 0x01) input |= IN_SW;                  /* A */
        if (input_fire_key) input |= IN_JUMP;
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
    if ((int)(ticks - next_frame) >= 0) {
        next_frame = ticks + 12;        /* atrasado: nao espera */
        return;
    }
    while ((int)(ticks - next_frame) < 0) {
        if (++guard > 20000U) {
            next_frame = ticks;
            break;
        }
    }
}

/* ---------------- estado do jogo ----------------
 * Posicoes em 1/16 de tile (0..128 na sala 8x8). pz em pixels de
 * altura (bloco = 12). game_state: 0 titulo, 1 jogando,
 * 4 morrendo, 5 fim de jogo, 6 vitoria. */

int score, hi_score;
int lives, delivered, carrying, days_left;
int room_id, room_dirty;
int px, py, pz, vz;
int game_state, cycle_t, invuln;
int jumps, pushes, transitions, deaths;
int dbg_enemy_x, dbg_enemy_y, dbg_block_tx, dbg_block_ty;
int dbg_obj_x, dbg_obj_y;
static int grounded, facing_back, facing_mirror, walk_frame;
static int move_acc, push_cd, pickup_cd, transform_t;
static int entry_px, entry_py, prev_input;
static int hud_dirty, status_dirty, frame_no, state_timer;
static int msg_timer;
static const char *msg_text;
static unsigned int rng_state;
static unsigned char visited[NROOMS];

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
}

static void set_msg(const char *s)
{
    msg_text = s;
    msg_timer = 150;
    status_dirty = 1;
}

/* ---------------- sala atual ---------------- */
static signed char tile_h[64];
static unsigned char tile_kind[64];     /* 0 vazio 1 fixo 2 empurr. 3 caldeirao */

static int tile_at(int tx, int ty)
{
    if (tx < 0 || tx > 7 || ty < 0 || ty > 7)
        return -1;
    return (ty << 3) + tx;
}

static int ground_h_at(int x, int y)
{
    int t = tile_at(x >> 4, y >> 4);
    if (t < 0)
        return 0;
    return tile_h[t];
}

struct enemy {
    char active, type, dirx, diry;
    int x, y, z, phase, tick;
};
static struct enemy enemies[2];

static unsigned char obj_room[14];
static unsigned char obj_x[14], obj_y[14], obj_state[14];
/* obj_state: 0 na sala, 1 carregado, 2 entregue */

static const char *const obj_names[14] = {
    "CALICE", "GEMA", "POCAO", "CHAVE", "COROA", "ORBE", "ANEL",
    "ESPADA", "ESCUDO", "LIVRO", "VELA", "MOEDA", "FLOR", "CRISTAL"
};

static const char *const room_names[12] = {
    "SALA DAS TOCHAS", "SALA DO ECO", "SALA DAS COLUNAS",
    "SALA DO VITRAL", "SALA DA FONTE", "SALA DAS ARMAS",
    "SALA DO RELOGIO", "SALA DAS SOMBRAS", "SALA DO JARDIM",
    "SALA DA BIBLIOTECA", "SALA DAS BANDEIRAS", "SALA DA LUA"
};

static void spawn_enemies(void)
{
    int i, n = room_table[room_id][1];
    int type = room_table[room_id][2];
    for (i = 0; i < 2; i++) {
        struct enemy *e = &enemies[i];
        int tx, ty, tries;
        e->active = 0;
        if (i >= n)
            continue;
        e->type = (char)((type + i) & 3);
        tx = i ? 6 : 1;
        ty = i ? 1 : 6;
        for (tries = 0; tries < 64; tries++) {
            int t = tile_at(tx, ty);
            if (tile_kind[t] == 0)
                break;
            tx++;
            if (tx > 7) {
                tx = 0;
                ty = (ty + 1) & 7;
            }
        }
        e->x = tx * 16 + 8;
        e->y = ty * 16 + 8;
        e->z = e->type == 2 ? 0 : 14;
        e->dirx = (room_id & 1) ? 1 : -1;
        e->diry = (room_id & 2) ? 1 : -1;
        e->phase = (int)(rnd() & 31);
        e->tick = 0;
        e->active = 1;
    }
}

static void load_room(void)
{
    const char *pat = room_patterns[room_table[room_id][0]];
    int tx, ty, i;
    for (ty = 0; ty < 8; ty++) {
        for (tx = 0; tx < 8; tx++) {
            char ch = pat[(ty << 3) + tx];
            int t = (ty << 3) + tx;
            tile_kind[t] = 0;
            tile_h[t] = 0;
            if (ch == 'a') { tile_kind[t] = 1; tile_h[t] = 4; }
            if (ch == 'b') { tile_kind[t] = 1; tile_h[t] = 8; }
            if (ch == '1') { tile_kind[t] = 1; tile_h[t] = 12; }
            if (ch == '2') { tile_kind[t] = 1; tile_h[t] = 24; }
            if (ch == '3') { tile_kind[t] = 1; tile_h[t] = 36; }
            if (ch == 'P') { tile_kind[t] = 2; tile_h[t] = 12; }
        }
    }
    /* portas sempre livres: centro de cada lado */
    {
        static const unsigned char doors[8][2] = {
            {0,3},{0,4},{7,3},{7,4},{3,0},{4,0},{3,7},{4,7}
        };
        for (i = 0; i < 8; i++) {
            int t = doors[i][1] * 8 + doors[i][0];
            tile_kind[t] = 0;
            tile_h[t] = 0;
        }
    }
    if (room_id == CAULDRON_ROOM) {
        static const unsigned char center[4][2] = {
            {3,3},{4,3},{3,4},{4,4}
        };
        for (i = 0; i < 4; i++) {
            int t = center[i][1] * 8 + center[i][0];
            tile_kind[t] = 3;
            tile_h[t] = 12;
        }
    }
    spawn_enemies();
    room_dirty = 1;
    hud_dirty = 1;
    status_dirty = 1;
    dbg_block_tx = -1;
    dbg_block_ty = -1;
    for (ty = 0; ty < 8; ty++)
        for (tx = 0; tx < 8; tx++)
            if (tile_kind[(ty << 3) + tx] == 2 && dbg_block_tx < 0) {
                dbg_block_tx = tx;
                dbg_block_ty = ty;
            }
}

/* ---------------- projecao isometrica ---------------- */
static int iso_x(int x, int y)
{
    int d = x - y;
    return 128 + (((d << 1) + d) >> 2);
}

static int iso_y(int x, int y, int z)
{
    int s = x + y;
    return 46 + (((s << 1) + s) >> 3) - z;
}

/* ---------------- desenho da sala estatica ----------------
 * A base (paredes, piso, saia) e uma imagem pre-computada em ROM
 * (tools/gen_data.py) copiada com LDIR; por cima vao o xadrez do
 * piso, as portas recortadas, a decoracao e os blocos (sprites).
 * Desenhar tudo em C custava ~2 s por sala no sccz80. */

static int has_neighbor(int dir)
{
    int rx = room_id & 7;
    int ry = room_id >> 3;
    if (dir == 0) return rx > 0;        /* oeste */
    if (dir == 1) return rx < 7;        /* leste */
    if (dir == 2) return ry > 0;        /* norte */
    return ry < 5;                      /* sul */
}

static void draw_decor(int side, int decor)
{
    int u0 = decor == 1 ? 74 : 16;
    int bx = side == 0 ? 128 - u0 : 128 + u0;
    int by = 46 + (u0 >> 1);
    int i;
    if (decor == 0) {                   /* janela em arco */
        for (i = 0; i < 12; i++) {
            plot(bx - 4, by - 28 + i);
            plot(bx + 4, by - 28 + i);
        }
        rect_fill(bx - 4, by - 28, 9, 1, 1);
        rect_fill(bx, by - 28, 1, 12, 1);
        rect_fill(bx - 4, by - 16, 9, 1, 1);
    } else if (decor == 1) {            /* bandeira */
        rect_fill(bx - 5, by - 30, 11, 1, 1);
        for (i = 0; i < 10; i++) {
            plot(bx - 5, by - 29 + i);
            plot(bx + 5, by - 29 + i);
            if ((i & 1) == 0)
                rect_fill(bx - 2, by - 29 + i, 5, 1, 1);
        }
    } else if (decor == 2) {            /* tocha */
        rect_fill(bx, by - 20, 1, 8, 1);
        rect_fill(bx - 2, by - 24, 5, 3, 1);
        rect_fill(bx, by - 27, 1, 3, 1);
        plot(bx - 1, by - 26);
        plot(bx + 1, by - 26);
    } else {                            /* vitral redondo */
        int r;
        for (r = -5; r <= 5; r++) {
            int w = 11 - iabs(r) * 2;
            plot(bx - (w >> 1), by - 23 + r);
            plot(bx + (w >> 1), by - 23 + r);
        }
        rect_fill(bx, by - 28, 1, 11, 1);
        rect_fill(bx - 5, by - 23, 11, 1, 1);
    }
}

static void cut_door_back(int side)
{
    /* porta na parede de fundo, centro em x=80 (oeste) ou 176 */
    int cx = side == 0 ? 80 : 176;
    int i;
    rect_fill(cx - 9, 45, 18, 25, 0);
    rect_fill(cx - 10, 45, 1, 26, 1);
    rect_fill(cx + 9, 45, 1, 26, 1);
    for (i = -9; i <= 9; i++)
        plot(cx + i, 44 - (9 - iabs(i)) / 3);
}

static void cut_door_front(int side)
{
    /* porta na saia frontal, centro em x=80 (sul) ou 176 (leste) */
    int cx = side == 0 ? 80 : 176;
    rect_fill(cx - 9, 112, 18, 20, 0);
    rect_fill(cx - 10, 106, 1, 26, 1);
    rect_fill(cx + 9, 106, 1, 26, 1);
    rect_fill(cx - 11, 104, 3, 2, 1);
    rect_fill(cx + 8, 104, 3, 2, 1);
}

static void draw_room_static(void)
{
    int tx, ty, s;
    int decor = room_table[room_id][3];
    int floor_style = room_table[room_id][4];
    copy_asm((unsigned char *)(0x8000 + HUD_H * 32), room_base,
             (STATUS_Y - HUD_H) * 32);
    /* xadrez do piso: faixas nos tiles de uma paridade */
    if (floor_style < 2) {
        for (ty = 0; ty < 8; ty++) {
            for (tx = 0; tx < 8; tx++) {
                int cx, cy;
                if (((tx + ty) & 1) != floor_style)
                    continue;
                cx = iso_x(tx * 16 + 8, ty * 16 + 8);
                cy = iso_y(tx * 16 + 8, ty * 16 + 8, 0);
                rect_fill(cx - 2, cy - 4, 4, 1, 1);
                rect_fill(cx - 8, cy, 16, 1, 1);
                rect_fill(cx - 2, cy + 4, 4, 1, 1);
            }
        }
    }
    if (has_neighbor(0))
        cut_door_back(0);
    if (has_neighbor(2))
        cut_door_back(1);
    if (has_neighbor(3))
        cut_door_front(0);
    if (has_neighbor(1))
        cut_door_front(1);
    draw_decor(0, decor);
    draw_decor(1, (decor + 1) & 3);
    /* blocos em ordem do pintor (soma tx+ty) */
    for (s = 0; s <= 14; s++) {
        for (tx = 0; tx < 8; tx++) {
            int t, idx, cx, cy;
            ty = s - tx;
            if (ty < 0 || ty > 7)
                continue;
            t = (ty << 3) + tx;
            if (tile_kind[t] != 1 && tile_kind[t] != 2)
                continue;
            if (tile_kind[t] == 2)
                idx = 5;
            else if (tile_h[t] <= 4)
                idx = 0;
            else if (tile_h[t] <= 8)
                idx = 1;
            else if (tile_h[t] <= 12)
                idx = 2;
            else if (tile_h[t] <= 24)
                idx = 3;
            else
                idx = 4;
            cx = iso_x(tx * 16 + 8, ty * 16 + 8);
            cy = iso_y(tx * 16 + 8, ty * 16 + 8, tile_h[t]);
            blit(cx - 12, cy - 6, spr_cube[idx], 0);
        }
    }
    copy_asm(STATIC_BUF + HUD_H * 32,
             (unsigned char *)(0x8000 + HUD_H * 32),
             (STATUS_Y - HUD_H) * 32);
    room_dirty = 0;
}

/* ---------------- HUD e barra de status ---------------- */
static void draw_hud(void)
{
    int i, rx, ry;
    rect_fill(0, 0, SCR_W, HUD_H, 0);
    draw_text(2, 3, "PONTOS", 1, 1);
    draw_num(28, 3, score, 6, 1);
    draw_text(58, 3, "OBJ", 1, 1);
    draw_num(72, 3, delivered, 2, 1);
    draw_text(80, 3, "/14", 1, 1);
    draw_text(98, 3, "DIA", 1, 1);
    draw_num(112, 3, days_left, 2, 1);
    /* arco do sol/lua */
    {
        int half = is_wolf ? cycle_t - NIGHT_START : cycle_t;
        int pos = half / 56;                    /* 0..24 */
        int ax = 132 + pos * 2;
        int ay = 8 - (pos < 12 ? pos >> 1 : (24 - pos) >> 1);
        for (i = 0; i <= 24; i += 3) {
            int gx = 132 + i * 2;
            int gy = 8 - (i < 12 ? i >> 1 : (24 - i) >> 1);
            rect_fill(gx, gy, 1, 1, 1);
        }
        if (is_wolf) {
            rect_fill(ax - 2, ay - 2, 4, 4, 1);
            rect_fill(ax, ay - 2, 3, 4, 0);     /* lua crescente */
        } else {
            rect_fill(ax - 2, ay - 2, 5, 5, 1);
            rect_fill(ax - 1, ay - 1, 3, 3, 0);
            rect_fill(ax, ay, 1, 1, 1);
        }
    }
    /* vidas */
    for (i = 0; i < lives && i < 6; i++) {
        int lx = 190 + i * 7;
        rect_fill(lx + 1, 1, 2, 2, 1);
        rect_fill(lx, 3, 4, 5, 1);
        rect_fill(lx + 1, 4, 2, 3, 0);
    }
    /* minimapa 8x6 das salas visitadas */
    for (ry = 0; ry < 6; ry++) {
        for (rx = 0; rx < 8; rx++) {
            int id = ry * 8 + rx;
            int mx = 238 + rx * 2;
            int my = 1 + ry * 2;
            if (id == room_id) {
                if ((frame_no >> 3) & 1)
                    rect_fill(mx, my, 2, 2, 1);
            } else if (visited[id]) {
                rect_fill(mx, my, 1, 1, 1);
            }
        }
    }
    rect_fill(0, HUD_H - 1, SCR_W, 1, 1);
    hud_dirty = 0;
}

static void draw_status(void)
{
    rect_fill(0, STATUS_Y, SCR_W, SCR_H - STATUS_Y, 0);
    rect_fill(0, STATUS_Y, SCR_W, 1, 1);
    if (msg_timer > 0 && msg_text) {
        draw_text_c(STATUS_Y + 7, msg_text, 1, 1);
    } else if (carrying >= 0) {
        draw_text(8, STATUS_Y + 7, "LEVANDO:", 1, 1);
        draw_text(44, STATUS_Y + 7, obj_names[carrying], 1, 1);
        draw_text(120, STATUS_Y + 7, "AO CALDEIRAO DO MAGO", 1, 1);
    } else {
        draw_text_c(STATUS_Y + 7,
                    room_id == CAULDRON_ROOM ?
                    "O MAGO AGUARDA OS OBJETOS" :
                    room_names[(room_id * 5 + 3) % 12], 1, 1);
    }
    status_dirty = 0;
}

/* ---------------- renderizacao incremental ---------------- */
static void draw_shadow(int x, int y, int z)
{
    int sx = iso_x(x, y);
    int sy = iso_y(x, y, 0) + 2;
    (void)z;
    rect_fill(sx - 6, sy, 12, 1, 1);
    rect_fill(sx - 4, sy + 1, 8, 1, 1);
}

static void draw_player(void)
{
    int sx = iso_x(px, py);
    int sy = iso_y(px, py, pz);
    const unsigned char *spr;
    int frame = walk_frame;
    if (invuln > 0 && transform_t <= 0 && (frame_no & 2))
        return;
    draw_shadow(px, py, pz);
    if (is_wolf) {
        spr = spr_wolf[(facing_back ? 2 : 0) + frame];
        blit(sx - 10, sy - 14, spr, facing_mirror);
    } else {
        spr = spr_man[(facing_back ? 2 : 0) + frame];
        blit(sx - 8, sy - 22, spr, facing_mirror);
    }
    if (carrying >= 0)
        blit(sx - 7, sy - (is_wolf ? 28 : 36), spr_obj[carrying], 0);
    if (transform_t > 0) {
        int i;
        for (i = 0; i < 8; i++) {
            int a = (frame_no * 3 + i * 5) & 15;
            static const signed char cx16[16] = {
                8,7,5,2,0,-2,-5,-7,-8,-7,-5,-2,0,2,5,7
            };
            static const signed char cy16[16] = {
                0,2,5,7,8,7,5,2,0,-2,-5,-7,-8,-7,-5,-2
            };
            rect_fill(sx + cx16[a], sy - 12 + cy16[a], 2, 2, 1);
        }
    }
}

static int prev_box[8][4];
static int prev_n;
static int cur_box[8][4];
static int cur_n;

static void add_box(int x, int y, int w, int h)
{
    if (cur_n >= 8)
        return;
    cur_box[cur_n][0] = x;
    cur_box[cur_n][1] = y;
    cur_box[cur_n][2] = w;
    cur_box[cur_n][3] = h;
    cur_n++;
}

static void render(void)
{
    int i;
    if (room_dirty) {
        draw_room_static();
        prev_n = 0;
    } else {
        for (i = 0; i < prev_n; i++)
            restore_box(prev_box[i][0], prev_box[i][1],
                        prev_box[i][2], prev_box[i][3]);
    }
    cur_n = 0;
    /* objetos da sala */
    dbg_obj_x = -1;
    dbg_obj_y = -1;
    for (i = 0; i < 14; i++) {
        if (obj_state[i] == 0 && obj_room[i] == room_id) {
            int sx = iso_x(obj_x[i], obj_y[i]);
            int sy = iso_y(obj_x[i], obj_y[i], 0);
            add_box(sx - 8, sy - 17, 16, 20);
            rect_fill(sx - 7, sy - 2, 14, 2, 1);   /* pedestal */
            blit(sx - 7, sy - 16, spr_obj[i], 0);
            if (dbg_obj_x < 0) {
                dbg_obj_x = obj_x[i];
                dbg_obj_y = obj_y[i];
            }
        }
    }
    /* inimigos */
    dbg_enemy_x = -1;
    dbg_enemy_y = -1;
    for (i = 0; i < 2; i++) {
        struct enemy *e = &enemies[i];
        int sx, sy, frame;
        if (!e->active)
            continue;
        sx = iso_x(e->x, e->y);
        sy = iso_y(e->x, e->y, e->z);
        frame = (frame_no >> 3) & 1;
        add_box(sx - 10, sy - 14, 20, 20);
        draw_shadow(e->x, e->y, e->z);
        blit(sx - 8, sy - 12, spr_enemy[e->type * 2 + frame],
             e->dirx < 0);
        if (dbg_enemy_x < 0) {
            dbg_enemy_x = e->x;
            dbg_enemy_y = e->y;
        }
    }
    if (room_id == CAULDRON_ROOM) {
        int depth = px + py;
        int csx = iso_x(64, 64);
        int csy = iso_y(64, 64, 0);
        add_box(csx - 36, csy - 38, 72, 42);
        if (depth < 128 && game_state == 1) {
            add_box(iso_x(px, py) - 14, iso_y(px, py, pz) - 40,
                    28, 46);
            draw_player();
        }
        blit(csx - 34, csy - 34, spr_wizard, 0);
        blit(csx - 15, csy - 18,
             (frame_no >> 4) & 1 ? spr_cauldron1 : spr_cauldron0, 0);
        if (depth >= 128 && game_state == 1) {
            add_box(iso_x(px, py) - 14, iso_y(px, py, pz) - 40,
                    28, 46);
            draw_player();
        }
    } else if (game_state == 1) {
        add_box(iso_x(px, py) - 14, iso_y(px, py, pz) - 40, 28, 46);
        draw_player();
    }
    prev_n = cur_n;
    for (i = 0; i < cur_n; i++) {
        prev_box[i][0] = cur_box[i][0];
        prev_box[i][1] = cur_box[i][1];
        prev_box[i][2] = cur_box[i][2];
        prev_box[i][3] = cur_box[i][3];
    }
    if (hud_dirty)
        draw_hud();
    if (status_dirty)
        draw_status();
}

/* ---------------- movimento e colisao ---------------- */
static int try_push(int tx, int ty, int dx, int dy)
{
    int t = tile_at(tx, ty);
    int nx = tx + dx;
    int ny = ty + dy;
    int nt, i;
    if (t < 0 || tile_kind[t] != 2)
        return 0;
    if (pz > 3 || push_cd > 0)
        return 0;
    nt = tile_at(nx, ny);
    if (nt < 0 || tile_kind[nt] != 0)
        return 0;
    if (nx == 0 || nx == 7 || ny == 0 || ny == 7)
        return 0;                       /* nao entope a porta */
    for (i = 0; i < 14; i++) {
        if (obj_state[i] == 0 && obj_room[i] == room_id &&
            (obj_x[i] >> 4) == nx && (obj_y[i] >> 4) == ny)
            return 0;
    }
    tile_kind[nt] = 2;
    tile_h[nt] = BLOCK_H;
    tile_kind[t] = 0;
    tile_h[t] = 0;
    pushes++;
    push_cd = 10;
    room_dirty = 1;
    dbg_block_tx = nx;
    dbg_block_ty = ny;
    sfx_start(8);
    return 1;
}

static int blocked_at(int x, int y, int dx, int dy)
{
    /* dois pontos da frente (raio 4 perpendicular) */
    int ox = dy * 4;
    int oy = dx * 4;
    int i;
    for (i = 0; i < 2; i++) {
        int cx = x + (i ? ox : -ox);
        int cy = y + (i ? oy : -oy);
        int t = tile_at(cx >> 4, cy >> 4);
        if (t < 0)
            continue;
        if (tile_h[t] > pz + 5) {
            if (tile_kind[t] == 2 && try_push(cx >> 4, cy >> 4, dx, dy))
                continue;
            return 1;
        }
    }
    return 0;
}

static void enter_room(int new_room, int nx, int ny)
{
    room_id = new_room;
    px = nx;
    py = ny;
    entry_px = nx;
    entry_py = ny;
    pz = 0;
    vz = 0;
    grounded = 1;
    transitions++;
    if (invuln < 25)
        invuln = 25;
    load_room();
    if (!visited[room_id]) {
        visited[room_id] = 1;
        add_score(10);
    }
    sfx_start(6);
    if (room_id == CAULDRON_ROOM)
        set_msg("SALA DO CALDEIRAO");
    else
        set_msg(room_names[(room_id * 5 + 3) % 12]);
}

static void move_axis(int dx, int dy)
{
    int nx = px + dx;
    int ny = py + dy;
    int lead_x = nx + dx * 5;
    int lead_y = ny + dy * 5;
    /* portas e bordas */
    if (nx < 6) {
        if (has_neighbor(0) && py >= 52 && py <= 76) {
            enter_room(room_id - 1, 122, py);
            return;
        }
        nx = 6;
        lead_x = nx + dx * 5;
    }
    if (nx > 122) {
        if (has_neighbor(1) && py >= 52 && py <= 76) {
            enter_room(room_id + 1, 6, py);
            return;
        }
        nx = 122;
        lead_x = nx + dx * 5;
    }
    if (ny < 6) {
        if (has_neighbor(2) && px >= 52 && px <= 76) {
            enter_room(room_id - 8, px, 122);
            return;
        }
        ny = 6;
        lead_y = ny + dy * 5;
    }
    if (ny > 122) {
        if (has_neighbor(3) && px >= 52 && px <= 76) {
            enter_room(room_id + 8, px, 6);
            return;
        }
        ny = 122;
        lead_y = ny + dy * 5;
    }
    if (blocked_at(lead_x, lead_y, dx, dy))
        return;
    px = nx;
    py = ny;
}

/* ---------------- objetos ---------------- */
static void check_objects(void)
{
    int i;
    if (pickup_cd > 0)
        return;
    /* entregar no caldeirao */
    if (carrying >= 0 && room_id == CAULDRON_ROOM) {
        if (iabs(px - 64) < 34 && iabs(py - 64) < 34) {
            obj_state[carrying] = 2;
            carrying = -1;
            delivered++;
            add_score(250);
            pickup_cd = 30;
            hud_dirty = 1;
            status_dirty = 1;
            sfx_start(3);
            if (delivered >= 14) {
                add_score(days_left * 100);
                game_state = 6;
                sfx_start(7);
            } else {
                set_msg("O MAGO ACEITA O OBJETO!");
            }
            return;
        }
    }
    for (i = 0; i < 14; i++) {
        if (obj_state[i] != 0 || obj_room[i] != room_id)
            continue;
        if (iabs(px - obj_x[i]) < 12 && iabs(py - obj_y[i]) < 12 &&
            pz < 14) {
            if (carrying >= 0) {
                /* troca: larga o atual aqui */
                obj_state[carrying] = 0;
                obj_room[carrying] = (unsigned char)room_id;
                obj_x[carrying] = (unsigned char)px;
                obj_y[carrying] = (unsigned char)py;
            }
            obj_state[i] = 1;
            carrying = i;
            pickup_cd = 30;
            status_dirty = 1;
            sfx_start(2);
            set_msg(obj_names[i]);
            return;
        }
    }
}

/* ---------------- inimigos ---------------- */
static void update_enemies(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        struct enemy *e = &enemies[i];
        int speed_div;
        if (!e->active)
            continue;
        e->tick++;
        e->phase++;
        speed_div = e->type == 1 ? 1 : e->type == 0 ? 3 : 2;
        if (is_wolf && e->type == 1)
            speed_div = 1;
        if ((e->tick % speed_div) == 0) {
            if (e->type == 0) {
                /* fantasma persegue devagar */
                if (px > e->x) e->x++;
                if (px < e->x) e->x--;
                if (py > e->y) e->y++;
                if (py < e->y) e->y--;
                e->dirx = px >= e->x ? 1 : -1;
            } else {
                int nx = e->x + e->dirx;
                int ny = e->y + e->diry;
                int t;
                if (nx < 8 || nx > 120) {
                    e->dirx = -e->dirx;
                    nx = e->x + e->dirx;
                }
                if (ny < 8 || ny > 120) {
                    e->diry = -e->diry;
                    ny = e->y + e->diry;
                }
                t = tile_at(nx >> 4, ny >> 4);
                if (e->type == 2 && t >= 0 && tile_h[t] > 3) {
                    e->dirx = -e->dirx;
                    e->diry = -e->diry;
                } else {
                    e->x = nx;
                    e->y = ny;
                }
            }
        }
        if (e->type == 0 || e->type == 1) {
            static const signed char sine8[8] = {
                0, 3, 5, 3, 0, -3, -5, -3
            };
            e->z = 14 + sine8[(e->phase >> 2) & 7];
        } else if (e->type == 3) {
            e->z = 12;
        } else {
            e->z = 0;
        }
        /* contato mata */
        if (invuln <= 0 && transform_t <= 0 &&
            iabs(px - e->x) < 10 && iabs(py - e->y) < 10 &&
            iabs(pz - e->z) < 13) {
            game_state = 4;
            state_timer = 50;
            deaths++;
            sfx_start(4);
            set_msg(is_wolf ? "O LOBO CAIU!" : "SABREMAN CAIU!");
            return;
        }
    }
}

/* ---------------- um passo de jogo ---------------- */
static void update_step(int input)
{
    int dx = 0, dy = 0;
    int moving = 0;
    if (push_cd > 0) push_cd--;
    if (pickup_cd > 0) pickup_cd--;
    if (invuln > 0) invuln--;
    if (transform_t > 0) transform_t--;
    if (msg_timer > 0) {
        msg_timer--;
        if (msg_timer == 0)
            status_dirty = 1;
    }

    if (game_state == 4) {              /* morrendo */
        if (--state_timer <= 0) {
            lives--;
            hud_dirty = 1;
            if (lives <= 0) {
                game_state = 5;
            } else {
                px = entry_px;
                py = entry_py;
                pz = 0;
                vz = 0;
                grounded = 1;
                invuln = 100;
                load_room();
                game_state = 1;
                status_dirty = 1;
            }
        }
        return;
    }
    if (game_state != 1)
        return;

    /* ciclo dia/noite */
    cycle_t++;
    if (cycle_t == NIGHT_START) {
        is_wolf = 1;
        transform_t = 40;
        invuln = 60;
        hud_dirty = 1;
        sfx_start(5);
        set_msg("A NOITE CAI... O LOBO DESPERTA!");
    }
    if (cycle_t >= CYCLE_STEPS) {
        cycle_t = 0;
        is_wolf = 0;
        transform_t = 40;
        invuln = 60;
        days_left--;
        hud_dirty = 1;
        sfx_start(5);
        if (days_left <= 0) {
            game_state = 5;
            set_msg("OS 40 DIAS ACABARAM!");
            return;
        }
        set_msg("AMANHECE... SABREMAN VOLTA!");
    }
    if ((cycle_t % 90) == 0)
        hud_dirty = 1;                  /* arco do sol/lua */

    if (transform_t > 20) {
        prev_input = input;
        return;                         /* transformando: parado */
    }

    if (input & IN_NW) dx--;
    if (input & IN_SE) dx++;
    if (input & IN_NE) dy--;
    if (input & IN_SW) dy++;
    if (dx != 0 || dy != 0) {
        moving = 1;
        facing_back = 0;
        if (dx < 0 || dy < 0)
            facing_back = 1;
        if (dx > 0 || dy > 0)
            facing_back = 0;
        facing_mirror = 0;
        if (dx < 0 || dy > 0)
            facing_mirror = 1;
        if (dx > 0 || dy < 0)
            facing_mirror = 0;
        /* lobo anda um pouco mais rapido */
        move_acc++;
        if (is_wolf && (move_acc & 1) == 0) {
            move_axis(dx, dy);
            if (game_state != 1)
                return;
        }
        move_axis(dx, 0);
        if (game_state != 1)
            return;
        move_axis(0, dy);
        if (game_state != 1)
            return;
        if ((frame_no & 5) == 0)
            walk_frame ^= 1;
    } else {
        walk_frame = 0;
    }
    (void)moving;

    /* pulo e gravidade */
    if ((input & IN_JUMP) && !(prev_input & IN_JUMP) && grounded) {
        vz = is_wolf ? 7 : 6;
        grounded = 0;
        jumps++;
        sfx_start(1);
    }
    prev_input = input;
    if (!grounded) {
        pz += vz;
        vz--;
        if (vz < -8)
            vz = -8;
        if (vz <= 0) {
            int g = ground_h_at(px, py);
            if (pz <= g) {
                pz = g;
                vz = 0;
                grounded = 1;
            }
        }
        if (pz < 0) {
            pz = 0;
            vz = 0;
            grounded = 1;
        }
    } else {
        int g = ground_h_at(px, py);
        if (g < pz - 5) {
            grounded = 0;               /* saiu da borda: cai */
            vz = 0;
        } else {
            pz = g;                     /* degraus */
        }
    }

    check_objects();
    if (game_state != 1)
        return;
    update_enemies();
}

/* ---------------- partida ---------------- */
static void setup_game(void)
{
    int i;
    score = 0;
    lives = 5;
    delivered = 0;
    carrying = -1;
    days_left = 40;
    cycle_t = 200;                      /* manha do primeiro dia */
    is_wolf = 0;
    jumps = 0;
    pushes = 0;
    transitions = 0;
    deaths = 0;
    invuln = 60;
    transform_t = 0;
    push_cd = 0;
    pickup_cd = 0;
    msg_timer = 0;
    msg_text = 0;
    prev_input = 0;
    facing_back = 1;
    facing_mirror = 0;
    walk_frame = 0;
    memset(visited, 0, sizeof(visited));
    for (i = 0; i < 14; i++) {
        obj_room[i] = obj_room0[i];
        obj_x[i] = (unsigned char)(obj_tile0[i][0] * 16 + 8);
        obj_y[i] = (unsigned char)(obj_tile0[i][1] * 16 + 8);
        obj_state[i] = 0;
    }
    room_id = START_ROOM;
    px = 56;
    py = 104;
    entry_px = px;
    entry_py = py;
    pz = 0;
    vz = 0;
    grounded = 1;
    visited[room_id] = 1;
    load_room();
    game_state = 1;
    hud_dirty = 1;
    status_dirty = 1;
    set_msg("LEVE 14 OBJETOS AO MAGO!");
    render();
    mirror_score();
}

static void play_game(void)
{
    unsigned int last_ticks;
    int step_acc = 0;
    setup_game();
    last_ticks = ticks;
    while (game_state == 1 || game_state == 4) {
        int input, dt, step;
        unsigned int now = ticks;
        step_acc += (int)(now - last_ticks);
        last_ticks = now;
        dt = step_acc / 12;
        step_acc -= dt * 12;
        if (dt < 1) dt = 1;
        if (dt > 3) dt = 3;
        frame_no++;
        input = read_input();
        for (step = 0; step < dt; step++)
            update_step(input);
        render();
        sfx_tick(dt, 1);
        frame_wait();
    }
}

/* ---------------- titulo e fim ---------------- */
static void draw_title(void)
{
    int i, x, y;
    game_state = 0;
    is_wolf = 0;
    clear_screen();
    /* estrelas e lua */
    for (i = 0; i < 60; i++) {
        x = (i * 53 + 17) & 255;
        y = (i * 37 + 11) % 90;
        rect_fill(x, y, 1, 1, 1);
    }
    rect_fill(228, 58, 18, 18, 1);
    rect_fill(234, 56, 16, 18, 0);
    /* castelo: torres com ameias e muralha */
    for (i = 0; i < 3; i++) {
        int tx = 36 + i * 72;
        int th = i == 1 ? 62 : 44;
        int ty = 150 - th;
        rect_fill(tx, ty, 34, th, 1);
        rect_fill(tx + 3, ty + 4, 28, th - 6, 0);
        for (x = tx; x < tx + 34; x += 8)
            rect_fill(x, ty - 6, 5, 6, 1);
        rect_fill(tx + 13, ty + 12, 8, 12, 1);   /* janela */
        rect_fill(tx + 15, ty + 14, 4, 10, 0);
        for (y = ty + 30; y < 146; y += 10)
            rect_fill(tx + 4, y, 26, 1, 1);
    }
    rect_fill(20, 132, 216, 18, 1);
    rect_fill(23, 135, 210, 15, 0);
    for (x = 20; x < 236; x += 10)
        rect_fill(x, 126, 6, 6, 1);
    rect_fill(118, 136, 20, 14, 1);              /* portao */
    rect_fill(121, 139, 14, 11, 0);
    rect_fill(0, 150, 256, 2, 1);
    /* Sabreman e lobo de guarda */
    blit(52, 152, spr_man[0], 0);
    blit(188, 158, spr_wolf[0], 1);
    draw_text_c(10, "KNIGHT LORE", 1, 4);
    draw_text_c(36, "MC-1000 - ROM B + PL48 48K", 1, 1);
    draw_text_c(46, "14 OBJETOS AO CALDEIRAO EM 40 DIAS", 1, 1);
    draw_text_c(56, "O/P/Q/A ANDA - M PULA", 1, 1);
    draw_text_c(182, "DR MARCELO COELHO SILVA", 1, 1);
}

static void wait_fire(int y, const char *prompt)
{
    int prev = 0xFFFF;
    for (;;) {
        int cur;
        read_input();
        cur = 0;
        if (input_fire_key)
            cur |= 1;
        if (input_fire_joy)
            cur |= 2;
        if (cur && !(prev & cur))
            return;
        prev = cur;
        frame_wait();
        frame_no++;
        sfx_tick(1, 0);
        if ((frame_no & 15) == 0) {
            rect_fill(0, y, SCR_W, 7, 0);
            if ((frame_no >> 4) & 1)
                draw_text_c(y, prompt, 1, 1);
        }
    }
}

static void title_screen(void)
{
    draw_title();
    wait_fire(166, "M TECLADO - FOGO JOYSTICK");
    control_joystick_mode = input_fire_joy && !input_fire_key;
    rng_state ^= (unsigned int)ticks;
    sound_off();
}

static void end_screen(void)
{
    int bw = 192, bx = (SCR_W - bw) / 2;
    rect_fill(bx, 52, bw, 84, 0);
    rect_fill(bx, 52, bw, 1, 1);
    rect_fill(bx, 135, bw, 1, 1);
    rect_fill(bx, 52, 1, 84, 1);
    rect_fill(bx + bw - 1, 52, 1, 84, 1);
    if (game_state == 6) {
        draw_text_c(62, "A MALDICAO ACABOU!", 1, 2);
        draw_text_c(84, "O MAGO LIBERTA SABREMAN", 1, 1);
        blit(120, 96, spr_man[0], 0);
    } else {
        draw_text_c(62, "FIM DE JOGO", 1, 2);
        draw_text_c(84, days_left <= 0 ?
                    "OS 40 DIAS ACABARAM" : "O CASTELO VENCEU", 1, 1);
        blit(118, 98, spr_wolf[0], 0);
    }
    draw_text(bx + 30, 122, "PONTOS", 1, 1);
    draw_num(bx + 58, 122, score, 6, 1);
    draw_text(bx + 104, 122, "RECORDE", 1, 1);
    draw_num(bx + 136, 122, hi_score, 6, 1);
    wait_fire(142, "FOGO VOLTA");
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
        end_screen();
    }
    return 0;
}
