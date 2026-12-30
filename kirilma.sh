#!/usr/bin/env bash
# Hata altında davranış. Kullanım: ./kirilma.sh fd | oldur | bellek
cd "$(dirname "$0")"; make -s || exit 1
yokla() { curl -s -m 3 http://127.0.0.1:8080/ && echo "  <- sunucu yanıt veriyor" || echo "SUNUCU YANIT VERMİYOR"; }
for S in ./sunucu_thread ./sunucu_epoll; do
  echo "=== $S : $1 ==="
  case $1 in
    fd)      # sunucuya yalnız 100 dosya tanımlayıcı, 500 bağlantı
      (ulimit -n 100; exec $S) & P=$!; sleep 1
      (ulimit -n 2000; wrk -t2 -c500 -d5s http://127.0.0.1:8080/)
      echo "açık fd: $(ls /proc/$P/fd | wc -l)"; sleep 1; yokla ;;
    oldur)   # yük altında kill -9
      ulimit -n 20000; $S & P=$!; sleep 1
      wrk -t2 -c1000 -d8s http://127.0.0.1:8080/ & W=$!
      sleep 3; kill -9 $P; wait $W; yokla
      $S & P=$!; sleep 1; echo "yeniden başlatıldı:"; yokla ;;
    bellek)  # cgroup ile 64 MB sınır (sudo ister)
      ulimit -n 20000
      sudo systemd-run --scope -q --unit=kirilma-$$-${S##*_} -p MemoryMax=64M -p MemorySwapMax=0 $S & P=$!
      sleep 2; wrk -t2 -c10000 -d10s http://127.0.0.1:8080/; yokla
      sudo dmesg | grep -i -E "oom|killed process" | tail -5
      sudo pkill -x "${S#./}" ;;
    *) echo "fd | oldur | bellek"; exit 1 ;;
  esac
  kill $P 2>/dev/null; wait $P 2>/dev/null; sleep 3
done
