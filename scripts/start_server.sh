#!/bin/bash
# 启动 Server（需先编译）
set -e
cd "$(dirname "$0")/.."
mkdir -p logs
if [ -f bin/ctp_server ]; then
  exec ./bin/ctp_server --port "${PORT:-7788}" --log-dir logs
else
  echo "Run from bin dir: ./ctp_server --port 7788"
  exit 1
fi
