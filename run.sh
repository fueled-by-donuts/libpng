#!/bin/bash
# run.sh <old source> <new source> <zlib-ng prefix> <old libvips dir> <new libvips dir> [cpu]
# Everything behind the numbers in the pull request; output goes to raw/. Linux x86-64, gcc, make, python3.
# The prefix has include/zlib.h and lib/libz.a. The libvips dirs hold a libvips-cpp.so (or libvips.so) linked with the old
# and the new library; without them the last part is skipped. resize must have been built first (see resize.c).
# "old-read" is the old source with --enable-intel-sse, which turns on its SSE2 read filters: it separates their share.
set -e; cd "$(dirname "$0")"; O=$(realpath "$1") N=$(realpath "$2") Z=$(realpath "$3") C=${6:-1}; mkdir -p raw build
F="-march=nehalem -O3 -fPIC"
for v in old new; do s=$O; X=; [ $v = new ] && { s=$N; X=--enable-intel-sse; }
  [ -d build/$v ] || { cp -a $s build/$v; (cd build/$v; CFLAGS="$F" CPPFLAGS="-I$Z/include" LDFLAGS="-L$Z/lib" ./configure --enable-static --disable-shared $X > c.log 2>&1; make -j2 libpng16.la > m.log 2>&1); }
  L="build/$v/.libs/libpng16.a $Z/lib/libz.a -lm"
  gcc -O2 -Ibuild/$v -I$Z/include part.c $L -Wl,--wrap=png_write_find_filter,--wrap=deflate -o build/part-$v
  gcc -O2 -Ibuild/$v -I$Z/include wr.c $L -o build/wr-$v
  for m in nehalem x86-64; do gcc -march=$m -O3 -w -fPIC -shared -fvisibility=hidden -DHAVE_CONFIG_H -Ibuild/$v -I$Z/include -DPNGWUTIL="\"$PWD/build/$v/pngwutil.c\"" unit.c build/$v/intel/filter_sse2_intrinsics.c -o build/$v-$m.so -Wl,-Bsymbolic $L; done; done
gcc -O2 fdiff.c -o build/fdiff -ldl
{ grep -m1 "model name" /proc/cpuinfo; gcc --version | head -1; date -u +%F; } > raw/machine.txt
echo "== the function"; python3 part.py raw/part.tsv 8 $C build/part-old build/part-new -- "img/kodim23.png 60" "img/kodim08.png 60" "img/aldrin-1600.png 15" | tee raw/part.txt
echo "== the library's tests, with the system's zlib as pngtest compares sizes"
for v in old new; do s=$O; X=; [ $v = new ] && { s=$N; X=--enable-intel-sse; }; [ -d build/chk-$v ] || cp -a $s build/chk-$v; (cd build/chk-$v; ./configure --disable-shared $X > c.log 2>&1; make check -j2 > k.log 2>&1; grep -E "^# (TOTAL|PASS|FAIL|ERROR)" k.log | tr '\n' ' ' | sed "s/^/$v: /"; echo); done | tee raw/check.txt
echo "== old and new function on random and extreme rows, every buffer next to an unreadable page"
for m in nehalem x86-64; do echo "-march=$m"; for a in "widths 1 30" "ties 3 3000000" "paeth 4 1" "large 5 20000"; do build/fdiff build/old-nehalem.so build/new-$m.so $a; done; done | tee raw/rows.txt
echo "== whole files: all settings for small images, some for big ones"
find $N/contrib $N/pngtest.png -name "*.png" -size -40k > build/small; find $N/contrib img -name "*.png" -size +39k > build/big
for v in old new; do { build/wr-$v build/small-$v all $(cat build/small); build/wr-$v build/big-$v few $(cat build/big); } & done; wait
for s in small big; do echo "$(wc -l < build/$s) $s images, $(wc -l < build/$s-new) files written, $(cut -f3 build/$s-new | sort -u | wc -l) different hashes, $(diff build/$s-old build/$s-new | grep -c '^<') differ"; done | tee raw/files.txt
[ -n "$5" ] || exit 0
echo "== a whole resize"; python3 ab.py raw/resize.tsv 8 $C old=$4 new=$5 -- "img/kodim23.png 400 png 30" "img/kodim08.png 768 png 10" "img/aldrin-1600.png 1200 png 5" "img/aldrin-1600.jpg 400 png 15" | tee raw/resize.txt
