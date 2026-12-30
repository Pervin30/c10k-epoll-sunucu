/* Olay döngülü sunucu: tek thread, non-blocking soket, epoll (LT ya da ET).
 * Kullanım: ./sunucu_epoll [-p port] [-e] [-t] [-b tampon]
 *   -e  edge-triggered   -t  olay başına TEK okuma (ET tuzağını göstermek için)
 */
#include "ortak.h"
#include <sys/epoll.h>

#define MAKS_FD 65536

struct baglanti {
    unsigned char durum;   /* istek ayrıştırma durumu */
    unsigned bekleyen;     /* gönderilecek yanıt sayısı */
    unsigned gonderilen;   /* sıradaki yanıtın gönderilen baytı */
    int yazma_bekliyor;    /* LT: EPOLLOUT açık mı */
};

static struct baglanti bag[MAKS_FD];
static volatile sig_atomic_t bitti;
static unsigned long uyanma, olay_say, istek_sayisi, reddedilen;
static int ep, et, tek_oku;
static size_t tampon_boy = 4096;

static void dur(int s) { (void)s; bitti = 1; }

/* 0: tamam ya da soket dolu, -1: bağlantı koptu */
static int yaz(int fd)
{
    struct baglanti *b = &bag[fd];
    while (b->bekleyen) {
        ssize_t n = write(fd, YANIT + b->gonderilen, YANIT_BOY - b->gonderilen);
        if (n < 0) {
            if (errno == EAGAIN) break;
            if (errno == EINTR) continue;
            return -1;
        }
        b->gonderilen += n;
        if (b->gonderilen == YANIT_BOY) { b->gonderilen = 0; b->bekleyen--; }
    }
    /* LT'de EPOLLOUT yalnızca gerektiğinde açılır, yoksa sürekli uyandırır. */
    int gerek = b->bekleyen > 0;
    if (!et && gerek != b->yazma_bekliyor) {
        struct epoll_event e = { .events = EPOLLIN | (gerek ? EPOLLOUT : 0), .data.fd = fd };
        epoll_ctl(ep, EPOLL_CTL_MOD, fd, &e);
        b->yazma_bekliyor = gerek;
    }
    return 0;
}

static int oku(int fd)
{
    char t[4096];
    for (;;) {
        ssize_t n = read(fd, t, tampon_boy);
        if (n == 0) return -1;
        if (n < 0) {
            if (errno == EINTR) continue;
            return errno == EAGAIN ? 0 : -1;
        }
        int k = istek_say(t, n, &bag[fd].durum);
        bag[fd].bekleyen += k;
        istek_sayisi += k;
        /* LT: kalan veri varsa çekirdek tekrar haber verir. ET: vermez. */
        if (!et || tek_oku) return 0;
    }
}

int main(int argc, char **argv)
{
    int port = 8080, o;
    while ((o = getopt(argc, argv, "p:etb:")) != -1) {
        if (o == 'p') port = atoi(optarg);
        else if (o == 'e') et = 1;
        else if (o == 't') tek_oku = 1;
        else if (o == 'b') tampon_boy = atoi(optarg);
        else return 1;
    }
    if (tampon_boy < 1 || tampon_boy > 4096) tampon_boy = 4096;

    signal(SIGPIPE, SIG_IGN);
    struct sigaction sa = { .sa_handler = dur };
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    int dinleyen = dinle(port, 1);
    int yedek = open("/dev/null", O_RDONLY);
    ep = epoll_create1(0);
    if (ep < 0) hata("epoll_create1");
    struct epoll_event e = { .events = EPOLLIN, .data.fd = dinleyen }, olay[1024];
    epoll_ctl(ep, EPOLL_CTL_ADD, dinleyen, &e);
    fprintf(stderr, "epoll sunucu: port %d, %s\n", port, et ? "ET" : "LT");

    while (!bitti) {
        int n = epoll_wait(ep, olay, 1024, -1);
        if (n < 0) { if (errno == EINTR) continue; hata("epoll_wait"); }
        uyanma++;
        olay_say += n;
        for (int i = 0; i < n; i++) {
            int fd = olay[i].data.fd;
            if (fd == dinleyen) {
                for (;;) {
                    int c = accept4(dinleyen, NULL, NULL, SOCK_NONBLOCK);
                    if (c < 0) {
                        if (errno == EMFILE || errno == ENFILE) {
                            fd_doldu(dinleyen, &yedek);
                            reddedilen++;
                        }
                        break;
                    }
                    if (c >= MAKS_FD) { close(c); continue; }
                    memset(&bag[c], 0, sizeof bag[c]);
                    struct epoll_event y = { .data.fd = c,
                        .events = et ? (EPOLLIN | EPOLLOUT | EPOLLET) : EPOLLIN };
                    if (epoll_ctl(ep, EPOLL_CTL_ADD, c, &y) < 0) close(c);
                }
                continue;
            }
            int kopuk = 0;
            if (olay[i].events & (EPOLLIN | EPOLLHUP | EPOLLERR)) kopuk = oku(fd) < 0;
            if (!kopuk) kopuk = yaz(fd) < 0;
            if (kopuk) close(fd);   /* close, epoll kaydını da siler */
        }
    }
    fprintf(stderr, "epoll_wait=%lu olay=%lu istek=%lu reddedilen=%lu\n",
            uyanma, olay_say, istek_sayisi, reddedilen);
    return 0;
}
