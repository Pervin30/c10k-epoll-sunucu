/* Bağlantı başına bir thread, bloklayan G/Ç. Kullanım: ./sunucu_thread [-p port] */
#include "ortak.h"
#include <pthread.h>

static void *isle(void *arg)
{
    int fd = (int)(long)arg;
    char t[4096];
    unsigned char durum = 0;
    for (;;) {
        ssize_t n = read(fd, t, sizeof t);          /* thread burada uyur */
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        for (int k = istek_say(t, n, &durum); k > 0; k--)
            for (size_t g = 0; g < YANIT_BOY;) {
                ssize_t y = write(fd, YANIT + g, YANIT_BOY - g);
                if (y <= 0) goto son;
                g += y;
            }
    }
son:
    close(fd);
    return NULL;
}

int main(int argc, char **argv)
{
    int port = 8080, o;
    while ((o = getopt(argc, argv, "p:")) != -1) {
        if (o == 'p') port = atoi(optarg);
        else return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    int dinleyen = dinle(port, 0);
    int yedek = open("/dev/null", O_RDONLY);
    pthread_attr_t oz;
    pthread_attr_init(&oz);
    pthread_attr_setdetachstate(&oz, PTHREAD_CREATE_DETACHED);
    fprintf(stderr, "thread sunucu: port %d\n", port);

    for (;;) {
        int c = accept(dinleyen, NULL, NULL);
        if (c < 0) {
            if (errno == EMFILE || errno == ENFILE) fd_doldu(dinleyen, &yedek);
            continue;
        }
        pthread_t th;
        int h = pthread_create(&th, &oz, isle, (void *)(long)c);
        if (h) { fprintf(stderr, "pthread_create: %s\n", strerror(h)); close(c); }
    }
}
