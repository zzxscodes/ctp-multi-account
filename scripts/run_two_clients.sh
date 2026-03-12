#!/bin/bash
# 启动 2 个 Client 连接同一 Server（测试多 Client）
set -e
SERVER="${1:-127.0.0.1:7788}"
cd "$(dirname "$0")/.."
if [ ! -f bin/ctp_client ]; then
  echo "Build first: cd build && cmake .. && make"
  exit 1
fi
echo "Client 1 connecting to $SERVER"
./bin/ctp_client --server "$SERVER" &
PID1=$!
sleep 1
echo "Client 2 connecting to $SERVER"
./bin/ctp_client --server "$SERVER" &
PID2=$!
wait $PID1 || true
wait $PID2 || true
