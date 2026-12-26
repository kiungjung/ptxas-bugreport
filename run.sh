#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
case "${1:-}" in
    ""|--offline) ;;
    *) echo "usage: ./run.sh [--offline]" >&2; exit 2 ;;
esac
cuda=${CUDA_HOME:-/usr/local/cuda}
export PATH="$cuda/bin:$PATH"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp copy.ptx "$tmp"
cp check.cpp "$tmp"
cd "$tmp"
ptxas --version
sed '/^    mov.u32 i, 0;/a\    mov.b16 curr, 0;' copy.ptx > init.ptx
ptxas -arch=sm_100a -O0 copy.ptx -o O0.cubin
ptxas -arch=sm_100a -O3 copy.ptx -o O3.cubin
ptxas -arch=sm_100a -O3 init.ptx -o init.cubin
for binary in O0.cubin O3.cubin init.cubin; do
    echo "=== $binary ==="
    nvdisasm -c "$binary" | sed -n '/\/\*0000\*\//,/ EXIT /p'
done
if [[ ${1:-} != --offline ]]; then
    "${CXX:-c++}" -std=c++17 -I"$cuda/include" check.cpp -lcuda -o check
    ./check O0.cubin O3.cubin init.cubin
fi
