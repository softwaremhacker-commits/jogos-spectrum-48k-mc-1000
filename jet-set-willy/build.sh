#!/bin/sh
# Recompila o Jet Set Willy MC-1000 nas DUAS versoes de video
# (RG6/HGR fiel 256x192 e CG6 colorida 128x192) e, de cada uma,
# a fita principal do modo de jogo (TLOAD) e a reserva BASIC
# (LOAD+RUN). REQUER ROM B + PL48 (48 KB): o binario passa de
# 16 KB e ocupa RAM acima de 0x4000. Usa o z88dk local do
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
zcc +mc1000 -subtype=gaming -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=1 \
    -Cz--audio -Cz--fast -o jsw-rg6 src/jetsetwilly.c
cp jsw-rg6 jsw-rg6.bin
zcc +mc1000 -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=1 \
    -Cz--audio -Cz--fast -o jsw-rg6-basic src/jetsetwilly.c
cp jsw-rg6-basic jsw-rg6-basic.bin
zcc +mc1000 -subtype=gaming -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=0 \
    -Cz--audio -Cz--fast -o jsw-cg6 src/jetsetwilly.c
cp jsw-cg6 jsw-cg6.bin
zcc +mc1000 -create-app -m -O3 -pragma-define:CRT_ENABLE_STDIO=0 -DVIDEO_RG6=0 \
    -Cz--audio -Cz--fast -o jsw-cg6-basic src/jetsetwilly.c
cp jsw-cg6-basic jsw-cg6-basic.bin
ls -lh jsw-rg6.bin jsw-rg6.cas jsw-rg6.wav \
       jsw-rg6-basic.bin jsw-rg6-basic.cas jsw-rg6-basic.wav \
       jsw-cg6.bin jsw-cg6.cas jsw-cg6.wav \
       jsw-cg6-basic.bin jsw-cg6-basic.cas jsw-cg6-basic.wav
