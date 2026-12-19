#!/usr/bin/env python3
"""Smoke test do Jet Set Willy MC-1000 num emulador Z80 generico
configurado para 48 KB (PL48): RAM de 0x0000 a 0xBFFF, pilha em
0xBFFF, binario gaming carregado em 0x0100 (passa de 16 KB e
ocupa a expansao acima de 0x4000, abaixo da janela de VRAM em
0x8000), entrada em 0x0200, AY-3-8910 simulado com a direcao do
reg7 imposta (comecando errada de proposito), porta 0x80 e IRQ
de 368 Hz. Variaveis lidas pelos enderecos do .map do build.

Uso: smoke_z80.py <binario-sem-extensao> <rg6|cg6>
Ex.: smoke_z80.py jsw-rg6 rg6  (gera preview-rg6.png e
     preview-title-rg6.png na pasta atual)

Cenarios:
  1. titulo -> M comeca (teclado) no banheiro: anda O/P, pula
     com Q e pousa, recolhe item, troca de sala pela direita,
     esteira empurra, piso fragil cede, corda agarra e sobe,
     queda longa mata e renasce, guardiao mata, previa no
     quarto principal, com todos os itens a cama vence, volta
     ao titulo, recomeca e a meia-noite encerra.
  2. fogo do joystick comeca: direita e cima (pulo).
"""
import os
import re
import sys
import z80

BIN = sys.argv[1] if len(sys.argv) > 1 else "jsw-rg6"
MODE = sys.argv[2] if len(sys.argv) > 2 else "rg6"
RG6 = MODE == "rg6"
SCR_W = 256 if RG6 else 128
VIDEO_PORT = 0x9E if RG6 else 0x98
ITEM_TOTAL = 66

symbols = {}
bss_end = 0
try:
    for line in open(BIN + ".map"):
        mm = re.match(r"(_\w+)\s+=\s+\$([0-9A-Fa-f]+)", line)
        if mm:
            symbols[mm.group(1)] = int(mm.group(2), 16)
        mm = re.match(r"__BSS_END_head\s+=\s+\$([0-9A-Fa-f]+)", line)
        if mm:
            bss_end = int(mm.group(1), 16)
except OSError:
    pass
for name in ("_score", "_lives", "_room", "_items_got",
             "_game_state", "_willy_x", "_willy_y", "_willy_fx",
             "_willy_fy", "_willy_vy", "_on_rope", "_time_min",
             "_deaths", "_rooms_seen", "_pl48_ok", "_invuln",
             "_apex_y", "_fall_grace", "_grounded",
             "_dbg_item_x", "_dbg_item_y", "_dbg_guard_x",
             "_dbg_guard_y", "_dbg_warp",
             "_control_joystick_mode"):
    if name not in symbols:
        print("SMOKE TEST: FALHOU (sem simbolo", name,
              "no .map; rode ./build.sh)")
        sys.exit(1)


class Sim:
    """MC-1000 com PL48: 48 KB de RAM (0x0000-0xBFFF)."""

    def __init__(self):
        self.m = z80.Z80Machine()
        self.m.set_memory_block(0x0100, open(BIN, "rb").read())
        self.m.set_memory_block(0x0038,
                                bytes([0xC3, 0x3B, 0x00, 0xED, 0x4D]))
        self.m.pc = 0x0200
        self.m.sp = 0xBFFF          # topo dos 48 KB
        self.ay_reg = 0
        self.ay_regs = [0] * 16
        self.ay_regs[7] = 0xFF      # direcao errada de proposito
        self.keylatch = 0xFF
        self.video_mode = None
        self.pressed = {line: 0 for line in range(8)}
        self.reg7_writes = 0
        self.direction_violations = 0
        self.m.set_output_callback(self.on_output)
        self.m.set_input_callback(self.on_input)

    def on_output(self, port, value):
        port &= 0xFF
        if port == 0x80:
            self.video_mode = value
        elif port == 0x20:
            self.ay_reg = value & 0x0F
        elif port == 0x60:
            reg = self.ay_reg
            if reg == 7:
                self.reg7_writes += 1
            if reg == 14:
                if self.ay_regs[7] & 0x40:
                    self.keylatch = value
                else:
                    self.direction_violations += 1
            self.ay_regs[reg] = value

    def on_input(self, port):
        port &= 0xFF
        if port == 0x40:
            if self.ay_reg == 15:
                if self.ay_regs[7] & 0x80:
                    self.direction_violations += 1
                    return self.ay_regs[15]
                data = 0xFF
                for line, mask in self.pressed.items():
                    if not (self.keylatch >> line) & 1:
                        data &= ~mask
                return data & 0xFF
            return self.ay_regs[self.ay_reg]
        return 0xFF

    def run(self, sec, sample=None):
        steps = int(sec * 368)
        for i in range(steps):
            self.m.ticks_to_stop = 3579545 // 368
            self.m.run()
            self.m.on_handle_active_int()
            if sample is not None and i % 6 == 0:
                sample(self)

    def press(self, line, mask, sec=0.3):
        self.pressed[line] = mask
        self.run(sec)
        self.pressed[line] = 0
        self.run(0.3)

    def hold(self, line, mask, sec):
        self.pressed[line] = mask
        self.run(sec)
        self.pressed[line] = 0

    def var(self, name):
        addr = symbols[name]
        value = self.m.memory[addr] | (self.m.memory[addr + 1] << 8)
        return value - 0x10000 if value & 0x8000 else value

    def poke(self, name, value):
        addr = symbols[name]
        self.m.memory[addr] = value & 0xFF
        self.m.memory[addr + 1] = (value >> 8) & 0xFF

    def pixel(self, x, y):
        b = self.m.memory[0x8000 + y * 32 + (x // (8 if RG6 else 4))]
        if RG6:
            return (b >> (7 - (x & 7))) & 1
        return (b >> (6 - (x & 3) * 2)) & 3

    def nonbg(self, y0=0, y1=192):
        bg = 0 if RG6 else 2
        return sum(1 for y in range(y0, y1) for x in range(SCR_W)
                   if self.pixel(x, y) != bg)


PALETTE = ([(0, 0, 0), (255, 255, 255)] if RG6 else
           [(0, 190, 0), (255, 230, 0), (0, 0, 200), (240, 30, 30)])


def save_png(sim, path):
    from PIL import Image
    img = Image.new("RGB", (SCR_W, 192))
    img.putdata([PALETTE[sim.pixel(x, y)]
                 for y in range(192) for x in range(SCR_W)])
    img = img.resize((768, 576), Image.NEAREST)
    img.save(path)
    print(path, "atualizado")


checks = []


def check(name, ok, detail=""):
    checks.append(ok)
    print(("OK  " if ok else "FALHA"), name, detail)


def poke_hold(sim, values, sec=0.25):
    sim.run(sec, sample=lambda s: [s.poke(k, v)
                                   for k, v in values.items()])


def wait_for(sim, pred, sec=10.0, hold=None):
    for _ in range(int(sec * 10)):
        if hold:
            poke_hold(sim, hold, 0.1)
        else:
            sim.run(0.1)
        if pred(sim):
            return True
    return pred(sim)


def press_until(sim, line, mask, pred, tries=8):
    for _ in range(tries):
        if pred(sim):
            return True
        sim.press(line, mask, 0.4)
    return pred(sim)


def warp(sim, room_no):
    sim.poke("_dbg_warp", room_no)
    return wait_for(sim, lambda s: s.var("_room") == room_no, 4,
                    hold={"_invuln": 500})


# ---------- cenario 1
bin_size = os.path.getsize(BIN + ".bin")
check("binario passa de 16 KB (exige PL48)",
      16384 < bin_size < 0x7E00 - 0x0100, "%d bytes" % bin_size)
check("BSS acima de 0x4000 e abaixo da VRAM 0x8000",
      0x4000 < bss_end < 0x7F00, hex(bss_end))

sim = Sim()
sim.run(3)
check("video %s (porta 0x80=0x%02X)" % (MODE.upper(), VIDEO_PORT),
      sim.video_mode == VIDEO_PORT, hex(sim.video_mode or 0))
check("prova de RAM da PL48 passou", sim.var("_pl48_ok") == 1)
check("reg7 configurado (IOA saida, IOB entrada)",
      (sim.ay_regs[7] & 0xC0) == 0x40, hex(sim.ay_regs[7]))
check("sem violacao de direcao do AY",
      sim.direction_violations == 0, str(sim.direction_violations))
mem = sim.m.memory
check("modo de jogo: pagina 0x0100 inicializada",
      mem[0x103] == 0xFF and mem[0x104] == 0x01 and mem[0x106] == 0x00
      and mem[0x11B] == 0xFF and mem[0x120] == 0xC9
      and mem[0x125] == 0xFF and mem[0x130] == 0xC9
      and mem[0x163] == 0x00 and mem[0x164] == 0x80)
check("vetor IM1 aponta para a IRQ propria",
      mem[0x38] == 0xC3 and (mem[0x39] | (mem[0x3A] << 8)) != 0x003B,
      hex(mem[0x39] | (mem[0x3A] << 8)))
check("tela de titulo desenhada", sim.nonbg() > 1500,
      str(sim.nonbg()))
save_png(sim, "preview-title-%s.png" % MODE)

press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim.run(1)
check("M comeca no banheiro, 7 vidas, relogio 19:00",
      sim.var("_control_joystick_mode") == 0
      and sim.var("_game_state") == 1 and sim.var("_room") == 9
      and sim.var("_lives") == 7 and sim.var("_items_got") == 0
      and sim.var("_time_min") >= 19 * 60,
      "sala=%d vidas=%d hora=%d" % (sim.var("_room"),
      sim.var("_lives"), sim.var("_time_min")))
check("sala desenhada (plataformas/chao/nome)",
      sim.nonbg(14, 192) > 800, str(sim.nonbg(14, 192)))

x0, y0 = sim.var("_willy_x"), sim.var("_willy_y")
sim.hold(0, 0x04, 0.6)              # P direita
check("P anda p/ direita", sim.var("_willy_x") >= x0 + 15,
      "x %d -> %d" % (x0, sim.var("_willy_x")))
peak = sim.var("_willy_x")
sim.hold(7, 0x02, 0.6)              # O esquerda
check("O anda p/ esquerda", sim.var("_willy_x") <= peak - 15,
      "x -> %d" % sim.var("_willy_x"))
sim.hold(1, 0x04, 0.35)             # Q pula (modo teclado)
check("Q pula", sim.var("_willy_y") <= y0 - 12,
      "y %d -> %d" % (y0, sim.var("_willy_y")))
check("pousa de volta sem morrer",
      wait_for(sim, lambda s: s.var("_willy_y") >= y0 - 1
               and s.var("_game_state") == 1, 4),
      "y -> %d estado=%d" % (sim.var("_willy_y"),
      sim.var("_game_state")))

# recolhe o item da sala encostando nele
ix, iy = sim.var("_dbg_item_x"), sim.var("_dbg_item_y")
poke_hold(sim, {"_invuln": 500, "_willy_fx": ix << 4,
                "_willy_fy": iy << 4}, 0.3)
check("recolhe item e pontua", sim.var("_items_got") >= 1
      and sim.var("_score") >= 100,
      "itens=%d pontos=%d" % (sim.var("_items_got"),
      sim.var("_score")))

# troca de sala pela direita (banheiro 9 -> quarto de hospedes 10)
poke_hold(sim, {"_invuln": 500, "_willy_fx": 238 << 4,
                "_willy_fy": 136 << 4}, 0.1)
sim.pressed[0] = 0x04               # P
ok = wait_for(sim, lambda s: s.var("_room") == 10, 4,
              hold={"_invuln": 500})
sim.pressed[0] = 0
check("sai pela direita p/ sala vizinha", ok,
      "sala=%d" % sim.var("_room"))

# esteira do banheiro (plataforma alta tipo 4 empurra p/ direita)
warp(sim, 9)
poke_hold(sim, {"_invuln": 500, "_willy_fx": 180 << 4,
                "_willy_fy": 16 << 4, "_willy_vy": 0}, 0.2)
wait_for(sim, lambda s: s.var("_willy_x") > 170
         and s.var("_willy_y") < 30, 4, hold={"_invuln": 500})
x0 = sim.var("_willy_x")
check("esteira empurra Willy",
      wait_for(sim, lambda s: s.var("_willy_x") >= x0 + 8, 6,
               hold={"_invuln": 500}),
      "x %d -> %d" % (x0, sim.var("_willy_x")))

# piso fragil do banheiro cede sob os pes
poke_hold(sim, {"_invuln": 500, "_willy_fx": 120 << 4,
                "_willy_fy": 88 << 4, "_willy_vy": 0}, 0.2)
wait_for(sim, lambda s: 80 < s.var("_willy_y") < 96, 4,
         hold={"_invuln": 500})
y0 = sim.var("_willy_y")
check("piso fragil cede e Willy cai",
      wait_for(sim, lambda s: s.var("_willy_y") > y0 + 10, 6,
               hold={"_invuln": 500}),
      "y %d -> %d" % (y0, sim.var("_willy_y")))

# corda da torre oeste (sala 0, corda no tile 15 -> x=124)
warp(sim, 0)
poke_hold(sim, {"_invuln": 500, "_willy_fx": 118 << 4,
                "_willy_fy": 100 << 4, "_willy_vy": 0}, 0.1)
sim.pressed[1] = 0x04               # Q: agarra e sobe
ok = wait_for(sim, lambda s: s.var("_on_rope") == 1
              and s.var("_willy_y") < 90, 4, hold={"_invuln": 500})
sim.pressed[1] = 0
check("agarra a corda e sobe", ok,
      "on_rope=%d y=%d" % (sim.var("_on_rope"), sim.var("_willy_y")))
sim.pressed[0] = 0x04               # P solta p/ direita
ok = wait_for(sim, lambda s: s.var("_on_rope") == 0, 4,
              hold={"_invuln": 500})
sim.pressed[0] = 0
check("solta a corda p/ o lado", ok)

# queda longa mata (apex forcado p/ simular queda de varios andares)
warp(sim, 9)
lives0 = sim.var("_lives")
poke_hold(sim, {"_invuln": 500, "_willy_fx": 60 << 4,
                "_willy_fy": 120 << 4, "_willy_vy": 40,
                "_apex_y": -200, "_fall_grace": 0,
                "_grounded": 0}, 0.05)
check("queda longa mata",
      wait_for(sim, lambda s: s.var("_game_state") == 2, 4),
      "estado=%d" % sim.var("_game_state"))
check("renasce com uma vida a menos",
      wait_for(sim, lambda s: s.var("_game_state") == 1, 6)
      and sim.var("_lives") == lives0 - 1,
      "vidas=%d" % sim.var("_lives"))

# guardiao mata no contato
for _ in range(40):
    if sim.var("_game_state") == 2:
        break
    gx, gy = sim.var("_dbg_guard_x"), sim.var("_dbg_guard_y")
    poke_hold(sim, {"_invuln": 0, "_willy_fx": gx << 4,
                    "_willy_fy": gy << 4}, 0.15)
check("contato com guardiao mata", sim.var("_game_state") == 2,
      "estado=%d" % sim.var("_game_state"))
wait_for(sim, lambda s: s.var("_game_state") == 1, 6)

# previa: quarto principal com Maria e a cama
warp(sim, 8)
poke_hold(sim, {"_invuln": 500, "_willy_fx": 210 << 4,
                "_willy_fy": 136 << 4}, 0.3)
wait_for(sim, lambda s: s.var("_willy_x") > 200
         and s.var("_willy_y") > 130, 4, hold={"_invuln": 500})
sim.poke("_invuln", 0)
best = (0, None)
for _ in range(20):
    sim.run(0.05)
    px = sim.nonbg(0, 12) * 4 + sim.nonbg()
    if px > best[0]:
        best = (px, bytes(sim.m.memory[0x8000:0x8000 + 6144]))
sim.m.set_memory_block(0x8000, best[1])
save_png(sim, "preview-%s.png" % MODE)
check("quarto principal desenhado", best[0] > 1200, str(best[0]))

# com todos os itens, Maria sai e a cama vence
sim.poke("_items_got", ITEM_TOTAL)
poke_hold(sim, {"_invuln": 500, "_willy_fx": 20 << 4,
                "_willy_fy": 136 << 4}, 0.4)
check("todos os itens + cama = venceu",
      wait_for(sim, lambda s: s.var("_game_state") == 4, 4),
      "estado=%d pontos=%d" % (sim.var("_game_state"),
      sim.var("_score")))
sim.run(1)
check("tela de vitoria desenhada", sim.nonbg(48, 136) > 300,
      str(sim.nonbg(48, 136)))
press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 0)
sim.run(2)
check("fogo volta ao titulo", sim.var("_game_state") == 0
      and sim.nonbg() > 1500, str(sim.nonbg()))

# recomeca e a meia-noite encerra
press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim.run(0.5)
sim.poke("_time_min", 23 * 60 + 59)
check("meia-noite encerra a partida",
      wait_for(sim, lambda s: s.var("_game_state") == 3, 6,
               hold={"_invuln": 500}),
      "hora=%d estado=%d" % (sim.var("_time_min"),
      sim.var("_game_state")))
check("sem violacao de direcao do AY no jogo",
      sim.direction_violations == 0, str(sim.direction_violations))
check("reg7 reescrito nas varreduras", sim.reg7_writes > 100,
      str(sim.reg7_writes))

# ---------- cenario 2: joystick
sim2 = Sim()
sim2.run(2)
press_until(sim2, 1, 0x20, lambda s: s.var("_game_state") == 1)
sim2.run(1)
check("fogo comeca no modo joystick",
      sim2.var("_control_joystick_mode") == 1
      and sim2.var("_game_state") == 1 and sim2.var("_room") == 9)
x0, y0 = sim2.var("_willy_x"), sim2.var("_willy_y")
sim2.hold(1, 0x10, 0.6)             # joystick direita
check("joystick direita anda", sim2.var("_willy_x") >= x0 + 15,
      "x %d -> %d" % (x0, sim2.var("_willy_x")))
sim2.hold(1, 0x02, 0.35)            # joystick cima = pulo
check("joystick cima pula", sim2.var("_willy_y") <= y0 - 12,
      "y %d -> %d" % (y0, sim2.var("_willy_y")))
check("nao travou (halted=False)", not sim2.m.halted)

ok = all(checks)
print("SMOKE TEST %s:" % MODE.upper(), "OK" if ok else "FALHOU",
      "(%d/%d verificacoes)" % (sum(checks), len(checks)))
sys.exit(0 if ok else 1)
