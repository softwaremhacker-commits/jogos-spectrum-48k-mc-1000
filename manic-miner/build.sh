#!/bin/sh
# Recompila o Manic Miner MC-1000 (ROM B + PL48, 48 KB) nas DUAS
# versoes de video (RG6/HGR fiel 256x192 e CG6 colorida 128x192)
# e, de cada uma, a fita principal do modo de jogo (TLOAD) e a
# reserva BASIC (LOAD+RUN). Usa o z88dk local do projeto do
# Freeway se existir, senao o do PATH.
set -e
cd "$(dirname "$0")"
for cand in ../../../../projects/freeway-mc1000/tools/z88dk \
            ../../../projects/freeway-mc1000/tools/z88dk \
            ../freeway-mc1000/tools/z88dk; do
    if [ -x "$cand/bin/zcc" ]; then
        Z88DK_HOME="$(cd "$cand" && pwd)"
        PATH="$Z88DK_HOME/bin:$PATH"
        ZCCCFG="$Z88DK_HOME/lib/config"
        export Z88DK_HOME PATH ZCCCFG
        break
    fi
done
zcc +mc1000 -subtype=gaming -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=1 \
    -Cz--audio -Cz--fast -o manic-rg6 src/manic.c
cp manic-rg6 manic-rg6.bin
zcc +mc1000 -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=1 \
    -Cz--audio -Cz--fast -o manic-rg6-basic src/manic.c
cp manic-rg6-basic manic-rg6-basic.bin
zcc +mc1000 -subtype=gaming -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=0 \
    -Cz--audio -Cz--fast -o manic-cg6 src/manic.c
cp manic-cg6 manic-cg6.bin
zcc +mc1000 -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=0 \
    -Cz--audio -Cz--fast -o manic-cg6-basic src/manic.c
cp manic-cg6-basic manic-cg6-basic.bin
ls -lh manic-rg6.bin manic-rg6.cas manic-rg6.wav \
       manic-rg6-basic.bin manic-rg6-basic.cas manic-rg6-basic.wav \
       manic-cg6.bin manic-cg6.cas manic-cg6.wav \
       manic-cg6-basic.bin manic-cg6-basic.cas manic-cg6-basic.wav
