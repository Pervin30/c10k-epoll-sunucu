#!/usr/bin/env bash
# LT ve ET kiplerinde sistem çağrılarını sayar (100 bağlantı, 10 s).
cd "$(dirname "$0")"; make -s || exit 1; mkdir -p sonuc
for k in lt et; do
  [ $k = et ] && E="-e" || E=""
  strace -c -o sonuc/strace_$k.txt ./sunucu_epoll $E 2> sonuc/strace_$k.sunucu.log &
  sleep 1
  wrk -t2 -c100 -d10s http://127.0.0.1:8080/ > sonuc/strace_$k.wrk.txt
  pkill -TERM -x sunucu_epoll; wait
  echo "=== $k ==="; cat sonuc/strace_$k.sunucu.log
  grep -E "calls|read|write|epoll_wait" sonuc/strace_$k.txt
done
