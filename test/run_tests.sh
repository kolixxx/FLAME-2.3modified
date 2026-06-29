#!/bin/bash
# Полный прогон FLAME 2.3 modified — без внешних NetFlow/IPFIX файлов.
# Покрывает все 9 программ (офлайн-режим, без сокетов).
#
# Запуск:
#   export PYTHONHOME=/usr
#   cd ~/flame-2.3modified/test   # или ~/flame-test после cp -r test
#   chmod +x run_tests.sh
#   ./run_tests.sh
#
# Опции:
#   EXEDIR=/usr/local/bin   WORKDIR=/tmp/flame_tests
#   QUIET=1                 MAX_FLOWS=500, без displayFlowHR
#   V5_FILE=/path/to.real.v5  — доп. тест на «настоящем» v5 (опционально)

set -e

EXEDIR="${EXEDIR:-/usr/local/bin}"
WORKDIR="${WORKDIR:-/tmp/flame_tests}"
V5_EXTRA="${V5_FILE:-}"
QUIET="${QUIET:-1}"
PASS=0
FAIL=0
SKIP=0

export PYTHONHOME="${PYTHONHOME:-/usr}"

die() { echo "FATAL: $*" >&2; exit 1; }

ok()   { echo "  >>> PASS: $*"; PASS=$((PASS+1)); }
bad()  { echo "  >>> FAIL: $*" >&2; FAIL=$((FAIL+1)); }
skip() { echo "  >>> SKIP: $*"; SKIP=$((SKIP+1)); }

need_bin() {
  [ -x "$EXEDIR/$1" ] || command -v "$1" >/dev/null 2>&1 || die "Нет $1 (EXEDIR=$EXEDIR, make install?)"
}

for b in FlowGenerator FlowModifier FlowMerger \
  Netflowv5Reader Netflowv5Writer Netflowv9Reader Netflowv9Writer \
  IPFixReader IPFixWriter; do
  need_bin "$b"
done

[ -f generate.py ] || die "Запускайте из каталога test/"
[ -f modify.py ]   || die "modify.py не найден"
[ -n "$PYTHONHOME" ] || die "export PYTHONHOME=/usr"

run() {
  local cmd=$1
  shift
  "$EXEDIR/$cmd" "$@"
}

mkdir -p "$WORKDIR"
cd "$(dirname "$0")"

echo "============================================================"
echo " FLAME 2.3 modified — полный тест (офлайн)"
echo " EXEDIR=$EXEDIR  WORKDIR=$WORKDIR  PYTHONHOME=$PYTHONHOME"
echo "============================================================"
echo ""

GEN_BAK=""
if [ "$QUIET" = "1" ]; then
  GEN_BAK="generate.py.run_tests.bak"
  cp -f generate.py "$GEN_BAK"
  sed -i 's/MAX_FLOWS = 100000/MAX_FLOWS = 500/' generate.py
  sed -i 's/^[[:space:]]*flow.displayFlowHR()/        # flow.displayFlowHR()/' generate.py
  trap ' [ -f "$GEN_BAK" ] && mv -f "$GEN_BAK" generate.py' EXIT
fi

killall Netflowv5Reader Netflowv5Writer Netflowv9Reader Netflowv9Writer \
  FlowGenerator FlowModifier FlowMerger IPFixReader IPFixWriter 2>/dev/null || true

cleanup() { rm -f pipe1 pipe2 pipe3; }
check_file() { [ -f "$1" ] && [ -s "$1" ]; }

# --- T01 FlowGenerator + Netflowv9Writer ---
echo "[T01] FlowGenerator + Netflowv9Writer"
cleanup; mkfifo pipe1
run FlowGenerator pipe1 generate.py &
run Netflowv9Writer pipe1 "$WORKDIR/t01_v9gen"
cleanup
if check_file "$WORKDIR/t01_v9gen1.dat.bz2"; then ok "t01_v9gen1.dat.bz2"; V9="$WORKDIR/t01_v9gen1.dat.bz2"
else bad "t01_v9gen1.dat.bz2"; fi
echo ""

# --- T02 FlowGenerator + Netflowv5Writer ---
echo "[T02] FlowGenerator + Netflowv5Writer"
cleanup; mkfifo pipe1
run FlowGenerator pipe1 generate.py &
run Netflowv5Writer pipe1 "$WORKDIR/t02_v5gen"
cleanup
if check_file "$WORKDIR/t02_v5gen1.dat.bz2"; then ok "t02_v5gen1.dat.bz2"; V5="$WORKDIR/t02_v5gen1.dat.bz2"
else bad "t02_v5gen1.dat.bz2"; fi
echo ""

# --- T03 Netflowv9Reader + Netflowv9Writer ---
echo "[T03] Netflowv9Reader + Netflowv9Writer (round-trip v9)"
if [ -f "$V9" ]; then
  cleanup; mkfifo pipe1
  run Netflowv9Reader "$V9" pipe1 &
  run Netflowv9Writer pipe1 "$WORKDIR/t03_v9rt"
  cleanup
  check_file "$WORKDIR/t03_v9rt1.dat.bz2" && ok "t03_v9rt1.dat.bz2" || bad "t03_v9rt1.dat.bz2"
else bad "нет входного v9"; fi
echo ""

# --- T04 Netflowv5Reader + Netflowv5Writer ---
echo "[T04] Netflowv5Reader + Netflowv5Writer (round-trip v5, синтетика)"
if [ -f "$V5" ]; then
  cleanup; mkfifo pipe1
  run Netflowv5Reader "$V5" pipe1 &
  run Netflowv5Writer pipe1 "$WORKDIR/t04_v5rt"
  cleanup
  check_file "$WORKDIR/t04_v5rt1.dat.bz2" && ok "t04_v5rt1.dat.bz2" || bad "t04_v5rt1.dat.bz2"
else bad "нет входного v5"; fi
echo ""

# --- T05 v9 -> v5 (конвертация через internal FlowRecord) ---
echo "[T05] Netflowv9Reader + Netflowv5Writer (v9 файл -> v5 файл)"
if [ -f "$V9" ]; then
  cleanup; mkfifo pipe1
  run Netflowv9Reader "$V9" pipe1 &
  run Netflowv5Writer pipe1 "$WORKDIR/t05_v9to5"
  cleanup
  check_file "$WORKDIR/t05_v9to51.dat.bz2" && ok "t05_v9to51.dat.bz2" || bad "t05_v9to51.dat.bz2"
else bad "нет v9"; fi
echo ""

# --- T06 FlowModifier pipeline ---
echo "[T06] Netflowv9Reader + FlowModifier + Netflowv9Writer"
if [ -f "$V9" ]; then
  cleanup; mkfifo pipe1 pipe2
  run Netflowv9Reader "$V9" pipe1 &
  run FlowModifier pipe1 pipe2 modify.py &
  run Netflowv9Writer pipe2 "$WORKDIR/t06_mod"
  cleanup
  check_file "$WORKDIR/t06_mod1.dat.bz2" && ok "t06_mod1.dat.bz2" || bad "t06_mod1.dat.bz2"
else bad "нет v9"; fi
echo ""

# --- T07 FlowMerger inject (v5 фон + синтетика) ---
echo "[T07] Netflowv5Reader + FlowGenerator + FlowMerger + Netflowv5Writer"
if [ -f "$V5" ]; then
  cleanup; mkfifo pipe1 pipe2 pipe3
  run Netflowv5Reader "$V5" pipe1 &
  run FlowGenerator pipe2 generate.py &
  run FlowMerger pipe3 pipe1 pipe2 &
  run Netflowv5Writer pipe3 "$WORKDIR/t07_inj"
  cleanup
  check_file "$WORKDIR/t07_inj1.dat.bz2" && ok "t07_inj1.dat.bz2" || bad "t07_inj1.dat.bz2"
else bad "нет v5"; fi
echo ""

# --- T08 IPFixWriter (v9 -> IPFIX) ---
echo "[T08] Netflowv9Reader + IPFixWriter"
if [ -f "$V9" ]; then
  cleanup; mkfifo pipe1
  run Netflowv9Reader "$V9" pipe1 &
  run IPFixWriter pipe1 "$WORKDIR/t08_ipfix"
  cleanup
  if check_file "$WORKDIR/t08_ipfix1.dat.bz2"; then
    ok "t08_ipfix1.dat.bz2"; IPFIX="$WORKDIR/t08_ipfix1.dat.bz2"
  else
    bad "t08_ipfix1.dat.bz2"
  fi
else bad "нет v9"; fi
echo ""

# --- T09 IPFixReader + IPFixWriter (round-trip IPFIX) ---
echo "[T09] IPFixReader + IPFixWriter (round-trip IPFIX)"
if [ -f "$IPFIX" ]; then
  cleanup; mkfifo pipe1
  run IPFixReader "$IPFIX" pipe1 &
  run IPFixWriter pipe1 "$WORKDIR/t09_ipfixrt"
  cleanup
  check_file "$WORKDIR/t09_ipfixrt1.dat.bz2" && ok "t09_ipfixrt1.dat.bz2" || bad "t09_ipfixrt1.dat.bz2"
else bad "нет ipfix (T08 должен был создать)"; fi
echo ""

# --- T10 опционально: реальный v5 с диска ---
if [ -n "$V5_EXTRA" ] && [ -f "$V5_EXTRA" ]; then
  echo "[T10] Netflowv5Reader + Netflowv5Writer (внешний v5: $V5_EXTRA)"
  cleanup; mkfifo pipe1
  run Netflowv5Reader "$V5_EXTRA" pipe1 &
  run Netflowv5Writer pipe1 "$WORKDIR/t10_extv5"
  cleanup
  check_file "$WORKDIR/t10_extv5rt1.dat.bz2" 2>/dev/null || check_file "$WORKDIR/t10_extv51.dat.bz2"
  if check_file "$WORKDIR/t10_extv51.dat.bz2"; then ok "t10_extv51.dat.bz2"
  else bad "внешний v5 round-trip"; fi
  echo ""
else
  skip "T10 внешний v5 (задайте V5_FILE=/path/to/trace.dat.bz2)"
  echo ""
fi

echo "============================================================"
echo " ИТОГ: PASS=$PASS  FAIL=$FAIL  SKIP=$SKIP"
echo " Артефакты: $WORKDIR"
ls -la "$WORKDIR" 2>/dev/null || true
echo "============================================================"

if [ "$FAIL" -gt 0 ]; then
  echo "Есть ошибки — пришлите полный вывод скрипта."
  exit 1
fi
echo "Все автоматические тесты пройдены."
exit 0
