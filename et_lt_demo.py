#!/usr/bin/env python3
"""16 baytlık tamponla tek istek yollar: LT ve ET farkını gösterir."""
import socket, subprocess, time

for ad, ek in [("LT, tek okuma", []), ("ET, tek okuma (hatalı)", ["-e", "-t"]),
               ("ET, EAGAIN'e kadar okuma", ["-e"])]:
    s = subprocess.Popen(["./sunucu_epoll", "-p", "8099", "-b", "16", *ek])
    time.sleep(0.5)
    c = socket.create_connection(("127.0.0.1", 8099))
    c.settimeout(2)
    c.sendall(b"GET / HTTP/1.1\r\nHost: deneme\r\nUser-Agent: demo\r\n\r\n")
    try:
        sonuc = "yanıt geldi" if c.recv(200) else "bağlantı kapandı"
    except socket.timeout:
        sonuc = "YANIT YOK (veri tamponda kaldı)"
    c.close()
    s.terminate(); s.wait()
    print(f"==> {ad}: {sonuc}\n", flush=True)
