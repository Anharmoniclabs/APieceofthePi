#!/bin/bash
# Run from the pi directory on a compatible Pi 5 with the proper dump in this directory.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
test "$(uname -m)" = aarch64
grep -aq 'Raspberry Pi 5' /proc/device-tree/model
exec 9>"$HOME/.pisp-lm.lock"
flock -n 9 || { echo 'PiSP in use'; exit 1; }
for n in 28 31 35; do
    test -c /dev/video"$n" && test -r /dev/video"$n" && test -w /dev/video"$n" || exit 1
    if command -v fuser >/dev/null && fuser -s /dev/video"$n"; then echo "Busy node $n"; exit 3; fi
done
unset PYTHONOPTIMIZE PYTHONPATH
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONNOUSERSITE=1
g++ -O2 -std=c++17 -Wall -Wextra -shared -fPIC pisp.cpp -o libpisp.so
python3 -B signed.py
if [[ "$#" == 0 ]]; then exit 0; fi
[[ "$#" == 1 && "$1" == --train ]] || exit 2
test ! -e articles.json && test ! -e data.npz || { echo "Use a fresh extraction for corpus generation"; exit 1; }
echo 'abed6bd476f01290d8d9a85f3baaeac0d3db46aa51f2c6dba7c30bae07a03cbb  simplewiki-latest-pages-articles-multistream.xml.bz2' | sha256sum --check -
python3 -B prepare.py
cmp articles.json ../data/split.json
echo '0a2de8e57391d47c87e9126bda4de902d97e6281dd8beed696fdd7fcf822e156  data.npz' | sha256sum --check -
run=$(mktemp -d ./repeat-XXXXXXXX)
echo "Pi repetition in $run/result"
python3 -B train.py --backend pisp --out "$run/result" --steps 4000
