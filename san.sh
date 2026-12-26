# the file writer over both trees' code with address and undefined behaviour sanitizers, new tree with SSE4.1 and with SSE2 only
cd /w/png; T=/w/sym/target-full
SRC="png pngerror pngget pngmem pngpread pngread pngrio pngrtran pngrutil pngset pngtrans pngwio pngwrite pngwtran pngwutil intel/intel_init intel/filter_sse2_intrinsics"
for m in nehalem x86-64; do cd new; gcc -march=$m -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -DHAVE_CONFIG_H -I. -I$T/include ../h/wr.c $(for s in $SRC; do echo $s.c; done) -o ../wr/san-$m $T/lib/libz.a -lm 2>&1 | grep -i error; cd ..; done
# every fourth small file, all settings
awk 'NR%4==1' wr/small.txt > wr/san.txt; wr/base wr/base.san.out all $(cat wr/san.txt)
for m in nehalem x86-64; do taskset -c $([ $m = nehalem ] && echo 2 || echo 3) setarch -R wr/san-$m wr/san-$m.out all $(cat wr/san.txt) > wr/san-$m.err 2>&1 & done; wait
for m in nehalem x86-64; do echo "san $m: $(wc -l < wr/san-$m.out) files, reports: $(grep -c "ERROR\|runtime error" wr/san-$m.err)"; cmp wr/san-$m.out wr/base.san.out && echo IDENTICAL; head -5 wr/san-$m.err; done
