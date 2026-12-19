#!/bin/sh
# Recompila o Sabre Wulf MC-1000 nas DUAS versoes de video (CG6
# colorida 128x192, principal, e RG6/HGR fiel 256x192) e, de cada
# uma, a fita principal do modo de jogo (TLOAD) e a reserva
# BASIC (LOAD+RUN). REQUER ROM B + PL48 (48 KB): os binarios
# passam de 16 KB e usam a RAM da expansao. Usa o z88dk local do
# projeto do Freeway se existir, senao o do PATH.
set -e
cd "$(dirname "$0")"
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
zcc +mc1000 -subtype=gaming -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=0 \
    -Cz--audio -Cz--fast -o sabre-wulf-cg6 src/sabre_wulf.c
cp sabre-wulf-cg6 sabre-wulf-cg6.bin
zcc +mc1000 -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=0 \
    -Cz--audio -Cz--fast -o sabre-wulf-cg6-basic src/sabre_wulf.c
cp sabre-wulf-cg6-basic sabre-wulf-cg6-basic.bin
zcc +mc1000 -subtype=gaming -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=1 \
    -Cz--audio -Cz--fast -o sabre-wulf-rg6 src/sabre_wulf.c
cp sabre-wulf-rg6 sabre-wulf-rg6.bin
zcc +mc1000 -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=1 \
    -Cz--audio -Cz--fast -o sabre-wulf-rg6-basic src/sabre_wulf.c
cp sabre-wulf-rg6-basic sabre-wulf-rg6-basic.bin
ls -lh sabre-wulf-cg6.bin sabre-wulf-cg6.cas sabre-wulf-cg6.wav \
       sabre-wulf-cg6-basic.bin sabre-wulf-cg6-basic.cas \
       sabre-wulf-cg6-basic.wav \
       sabre-wulf-rg6.bin sabre-wulf-rg6.cas sabre-wulf-rg6.wav \
       sabre-wulf-rg6-basic.bin sabre-wulf-rg6-basic.cas \
       sabre-wulf-rg6-basic.wav
grep -E "__BSS_END_tail" sabre-wulf-cg6.map sabre-wulf-rg6.map
