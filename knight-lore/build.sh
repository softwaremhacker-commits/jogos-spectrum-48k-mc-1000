#!/bin/sh
# Recompila o Knight Lore MC-1000 (RG6/HGR fiel 256x192):
# fita principal do modo de jogo (TLOAD) e reserva BASIC
# (LOAD+RUN). EXIGE ROM B + PL48 (48 KB): o binario passa de
# 16 KB e o buffer da sala fica em $A000. Usa o z88dk local do
# projeto do Freeway se existir, senao o do PATH.
set -e
cd "$(dirname "$0")"
python3 tools/gen_data.py
for cand in ../../../../projects/freeway-mc1000/tools/z88dk \
            ../freeway-mc1000/tools/z88dk; do
    if [ -x "$cand/bin/zcc" ]; then
        Z88DK_HOME="$(cd "$cand" && pwd)"
        PATH="$Z88DK_HOME/bin:$PATH"
        ZCCCFG="$Z88DK_HOME/lib/config"
        export Z88DK_HOME PATH ZCCCFG
        break
    fi
done
zcc +mc1000 -subtype=gaming -create-app -m -O3 \
    -pragma-define:CRT_ENABLE_STDIO=0 \
    -Cz--audio -Cz--fast -o knightlore-rg6 src/knightlore.c
cp knightlore-rg6 knightlore-rg6.bin
zcc +mc1000 -create-app -m -O3 \
    -pragma-define:CRT_ENABLE_STDIO=0 \
    -Cz--audio -Cz--fast -o knightlore-rg6-basic src/knightlore.c
cp knightlore-rg6-basic knightlore-rg6-basic.bin
ls -lh knightlore-rg6.bin knightlore-rg6.cas knightlore-rg6.wav \
       knightlore-rg6-basic.bin knightlore-rg6-basic.cas \
       knightlore-rg6-basic.wav
grep -E "__BSS_END_head|__CODE_END_head" knightlore-rg6.map \
       knightlore-rg6-basic.map || true
