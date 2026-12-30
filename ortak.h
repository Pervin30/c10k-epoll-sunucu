/* İki sunucunun ortak kısmı: dinleme soketi, HTTP yanıtı, istek sayma. */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static const char YANIT[] =
    "HTTP/1.1 200 OK\r\nContent-Length: 7\r\nContent-Type: text/plain\r\n\r\nMerhaba";
#define YANIT_BOY (sizeof(YANIT) - 1)

static void hata(const char *m) { perror(m); exit(1); }

static int dinle(int port, int bloklamasin)
{
    int fd = socket(AF_INET, SOCK_STREAM | (bloklamasin ? SOCK_NONBLOCK : 0), 0);
    if (fd < 0) hata("socket");
    int bir = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &bir, sizeof bir);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(port),
                             .sin_addr.s_addr = htonl(INADDR_ANY) };
    if (bind(fd, (struct sockaddr *)&a, sizeof a) < 0) hata("bind");
    if (listen(fd, 4096) < 0) hata("listen");
    return fd;
}

/* Boş satırı (\r\n\r\n) sayar; istek parça parça gelse de durum korunur. */
static int istek_say(const char *b, ssize_t n, unsigned char *durum)
{
    static const char son[] = "\r\n\r\n";
    int adet = 0;
    for (ssize_t i = 0; i < n; i++) {
        if (b[i] == son[*durum]) (*durum)++;
        else *durum = (b[i] == '\r');
        if (*durum == 4) { adet++; *durum = 0; }
    }
    return adet;
}

/* fd sınırı dolunca: yedek fd'yi bırak, bağlantıyı kabul edip hemen kapat. */
static void fd_doldu(int dinleyen, int *yedek)
{
    close(*yedek);
    /* Bloklayan sokette, bekleyen yokken accept() sonraki istemciyi yutardı. */
    struct pollfd p = { .fd = dinleyen, .events = POLLIN };
    if (poll(&p, 1, 100) > 0) {
        int c = accept(dinleyen, NULL, NULL);
        if (c >= 0) close(c);
    }
    *yedek = open("/dev/null", O_RDONLY);
}
