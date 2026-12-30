#!/usr/bin/env bash
# Her model için TEKRAR kez: sunucuyu aç, wrk ile yükle, /proc'tan ölç.
# Kullanım: ./olc.sh    (ayar: BAGLANTI=1000 TEKRAR=3 SURE=20 ./olc.sh)
set -u
cd "$(dirname "$0")"
BAGLANTI=${BAGLANTI:-10000}; TEKRAR=${TEKRAR:-5}; SURE=${SURE:-30}; PORT=8080
ulimit -n 20000 || { echo "ulimit -n 20000 yapılamadı (BENIOKU.md)"; exit 1; }
command -v wrk >/dev/null || { echo "wrk yok: sudo apt install wrk"; exit 1; }
make -s || exit 1
mkdir -p sonuc
CSV=sonuc/olcum.csv
echo "model,tekrar,baglanti,thread,rss_kb,vsz_kb,cekirdek_yigin_kb,cs_saniye,istek_saniye,p50_ms,p99_ms,soket_hatasi" > $CSV

cs_topla() { cat /proc/$1/task/*/status 2>/dev/null | awk '/ctxt_switches/{t+=$2} END{print t+0}'; }
alan()     { awk -v a="$2:" '$1==a{print $2}' /proc/$1/status; }
yigin()    { awk '/^KernelStack/{print $2}' /proc/meminfo; }
ms()       { awk -v v="$1" 'BEGIN{n=v+0; if(v~/us$/)n/=1000; else if(v~/[0-9]s$/)n*=1000; else if(v~/m$/)n*=60000; print n}'; }

for t in $(seq 1 $TEKRAR); do
  for model in thread epoll_lt epoll_et; do
    case $model in
      thread)   KOMUT="./sunucu_thread -p $PORT" ;;
      epoll_lt) KOMUT="./sunucu_epoll -p $PORT" ;;
      epoll_et) KOMUT="./sunucu_epoll -p $PORT -e" ;;
    esac
    y0=$(yigin)
    $KOMUT 2> sonuc/$model-$t.sunucu.log & S=$!
    sleep 1
    kill -0 $S 2>/dev/null || { echo "sunucu açılmadı"; cat sonuc/$model-$t.sunucu.log; exit 1; }
    wrk -t2 -c$BAGLANTI -d${SURE}s --timeout 10s --latency http://127.0.0.1:$PORT/ > sonuc/$model-$t.wrk.txt & W=$!
    sleep $((SURE/2))                      # yük oturduktan sonra ölç
    bag=$(ss -Htn state established "( sport = :$PORT )" | wc -l)
    th=$(alan $S Threads); rss=$(alan $S VmRSS); vsz=$(alan $S VmSize)
    ky=$(( $(yigin) - y0 ))
    c0=$(cs_topla $S); sleep 5; c1=$(cs_topla $S)
    wait $W
    kill $S; wait $S 2>/dev/null
    f=sonuc/$model-$t.wrk.txt
    rps=$(awk '/^Requests\/sec/{print $2}' $f)
    p50=$(ms "$(awk '$1=="50%"{print $2}' $f)"); p99=$(ms "$(awk '$1=="99%"{print $2}' $f)")
    err=$(awk '/Socket errors/{gsub(",",""); print $4+$6+$8+$10}' $f)
    echo "$model,$t,$bag,$th,$rss,$vsz,$ky,$(( (c1-c0)/5 )),$rps,$p50,$p99,${err:-0}" | tee -a $CSV
    sleep 5                                # TIME_WAIT ve thread'ler temizlensin
  done
done
python3 ozet.py $CSV | tee sonuc/ozet.txt
