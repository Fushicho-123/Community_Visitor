#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXE="$ROOT/build/visitor"
if [[ ! -x "$EXE" ]]; then
  echo "未找到 $EXE，请先运行 make" >&2
  exit 1
fi

DB="$ROOT/tests/smoke.db"
OUT="$ROOT/tests/smoke_output.txt"
ERR="$ROOT/tests/smoke_error.txt"
EXPORT="$ROOT/tests/visits_export.csv"

rm -f "$DB" "$DB-wal" "$DB-shm" "$EXPORT"
"$EXE" --console --db "$DB" < "$ROOT/tests/smoke_input.txt" > "$OUT" 2> "$ERR"

for expected in "首次运行已创建演示账号" "居民档案修改成功" "门岗账号修改成功" "门岗账号删除成功" "签入成功" "该访客在黑名单中" "签离成功" "统计报表" "导出访客记录"; do
  if ! grep -Fq "$expected" "$OUT"; then
    echo "断言失败：$expected" >&2
    exit 1
  fi
done

if [[ ! -f "$EXPORT" ]]; then
  echo "未找到导出文件：$EXPORT" >&2
  exit 1
fi

echo "SMOKE_TEST_PASS: 登录、居民修改、门岗修改/删除、签入、黑名单拦截、签离、查询、统计、CSV 导出均通过。"
