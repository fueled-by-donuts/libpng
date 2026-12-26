# a real 32-bit build: size_t is 4 bytes, and rows of 32 MiB and more take the overflow path
apt-get install -y gcc-multilib libz-dev:amd64 lib32z1-dev >/tmp/apt.log 2>&1 || { apt-get update >/dev/null 2>&1; apt-get install -y gcc-multilib lib32z1-dev >/tmp/apt.log 2>&1; } || tail -3 /tmp/apt.log
cd /w/png; rm -rf m32; mkdir m32
for t in base new; do mkdir m32/$t; (cd m32/$t; X=--enable-intel-sse; /w/png/$t.src/configure --host=i686-pc-linux-gnu CC="gcc -m32" CFLAGS="-O2 -msse2" --disable-shared $X >c.log 2>&1; make -j2 >m.log 2>&1; echo "$t: exit $? warnings $(grep -c warning: m.log)"; make check >k.log 2>&1; grep -E "^# (TOTAL|PASS|FAIL)" k.log | tr '\n' ' '; echo)
 gcc -m32 -O2 -msse2 -Im32/$t -I$t.src h/wr.c -o m32/wr-$t m32/$t/.libs/libpng16.a -lz -lm
 gcc -m32 -O2 -msse2 -fPIC -shared -fvisibility=hidden -DHAVE_CONFIG_H -Im32/$t -I$t.src -DPNGWUTIL="\"/w/png/$t.src/pngwutil.c\"" h/unit.c $t.src/intel/filter_sse2_intrinsics.c -o so/m32-$t.so -Wl,-Bsymbolic m32/$t/.libs/libpng16.a -lz -lm 2>&1 | grep error; done
nm m32/wr-new | grep write_filter_row
gcc -m32 -O2 h/fdiff.c -o fdiff32 -ldl; gcc -m32 -O2 h/huge.c -o huge32 -ldl
FD=./fdiff32 B=so/m32-base.so bash h/fdiff.sh so/m32-new.so 1
./huge32 so/m32-base.so so/m32-new.so
m32/wr-base m32/base.out all $(cat wr/san.txt); m32/wr-new m32/new.out all $(cat wr/san.txt); wc -l < m32/new.out; cmp m32/base.out m32/new.out && echo IDENTICAL
