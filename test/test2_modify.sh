#!/bin/sh
# Тест 2: Netflowv9Reader -> FlowModifier -> Netflowv9Writer
# Запуск: export PYTHONHOME=/usr && cd ~/flame-test && ./test2_modify.sh

set -e
EXEDIR="${EXEDIR:-/usr/local/bin}"
INPUT="${INPUT:-/tmp/flame_test_out1.dat.bz2}"
OUTPREFIX="${OUTPREFIX:-/tmp/modified_out}"

export PYTHONHOME="${PYTHONHOME:-/usr}"
[ -n "$PYTHONHOME" ] || { echo "Need: export PYTHONHOME=/usr"; exit 1; }
[ -f "$INPUT" ] || { echo "File not found: $INPUT"; exit 1; }
[ -f modify.py ] || { echo "Run from ~/flame-test (modify.py missing)"; exit 1; }

killall Netflowv9Reader FlowModifier Netflowv9Writer 2>/dev/null || true
rm -f pipe1 pipe2
mkfifo pipe1 pipe2

echo "Starting pipeline (3 processes)..."
echo "  INPUT=$INPUT"
echo "  OUT=$OUTPREFIX" "-> ${OUTPREFIX}1.dat.bz2"
echo ""

# Reader и Modifier в фоне; Writer в foreground — так видно завершение
$EXEDIR/Netflowv9Reader "$INPUT" pipe1 &
PID_R=$!
$EXEDIR/FlowModifier pipe1 pipe2 modify.py &
PID_M=$!
$EXEDIR/Netflowv9Writer pipe2 "$OUTPREFIX"
wait $PID_R $PID_M 2>/dev/null || true

rm -f pipe1 pipe2
echo ""
if [ -f "${OUTPREFIX}1.dat.bz2" ]; then
  echo "OK: ${OUTPREFIX}1.dat.bz2 ($(stat -c%s "${OUTPREFIX}1.dat.bz2" 2>/dev/null || stat -f%z "${OUTPREFIX}1.dat.bz2") bytes)"
else
  echo "FAILED: ${OUTPREFIX}1.dat.bz2 not created"
  exit 1
fi
