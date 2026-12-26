# fdiff.sh <new.so> [scale] [prefix command, such as qemu]   all row tests of one build against the original
cd /w/png; [ fdiff -nt h/fdiff.c ] || gcc -O2 -Wall h/fdiff.c -o fdiff -ldl; N=$1; S=${2:-1}; shift 2 2>/dev/null || shift
echo "== $N $*"
$* ${FD:-./fdiff} ${B:-so/base.so} $N widths 1 $((30*S)); $* ${FD:-./fdiff} ${B:-so/base.so} $N widths 2 $((30*S))
$* ${FD:-./fdiff} ${B:-so/base.so} $N ties 3 $((3000000*S)); $* ${FD:-./fdiff} ${B:-so/base.so} $N paeth 4 1
$* ${FD:-./fdiff} ${B:-so/base.so} $N large 5 $((20000*S)); $* ${FD:-./fdiff} ${B:-so/base.so} $N real 6 $((1000*S)) raw/*.raw
