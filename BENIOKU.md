# epoll ile Olay Döngülü Sunucu (C10K) — Proje 006

Aynı HTTP sunucusunun iki modeli: bağlantı başına thread (`sunucu_thread.c`)
ve epoll olay döngüsü (`sunucu_epoll.c`, LT ve ET).

## Kurulum (Ubuntu 24.04; 2 çekirdek ve 4 GB önerilir)
    sudo apt update
    sudo apt install build-essential wrk curl iproute2 strace python3
    chmod +x *.sh
    make

## Çalıştırma
    ./sunucu_epoll            # LT, port 8080
    ./sunucu_epoll -e         # ET
    ./sunucu_thread
    curl http://127.0.0.1:8080/

## Ölçüm ve deneyler
    ./olc.sh                  # 3 model x 5 tekrar, 10 000 bağlantı; sonuc/ klasörü
    python3 et_lt_demo.py     # ET ve LT tetikleme farkı
    ./strace_olc.sh           # LT ve ET'de sistem çağrısı sayıları (strace -c)
    ./kirilma.sh fd           # fd sınırı
    ./kirilma.sh oldur        # yük altında kill -9
    ./kirilma.sh bellek       # 64 MB bellek sınırı (sudo)

`ulimit -n 20000` hata verirse: `ulimit -Hn` değerine bakın.

## Ölçümün sınırları
- Yük üreteci (wrk) sunucuyla aynı makinede; işlemciyi paylaşırlar.
- RSS, çekirdekteki thread yığınlarını içermez; o yüzden KernelStack ayrıca ölçülür
  (sistem genelindeki değişimdir).
- Context switch, yük sırasında 5 saniyelik pencerede ölçülür.

## Hazır kod ve kaynaklar
- Dan Kegel, The C10K problem
- man 7 epoll, man 2 accept4, man 3 pthread_create
- wrk: https://github.com/wg/wrk

## Yapay zekâ kullanımı
Claude (Anthropic): sunucuların, ölçüm ve kırılma betiklerinin ilk sürümü.
Doğrulama: Ubuntu 24.04 sanal makinemde derledim; ET/LT deneyini, 5 tekrarlı ölçümü, strace ölçümünü ve üç kırılma testini çalıştırdım.
