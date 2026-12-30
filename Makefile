CFLAGS = -O2 -Wall -Wextra -pthread
all: sunucu_epoll sunucu_thread
sunucu_epoll: sunucu_epoll.c ortak.h
	$(CC) $(CFLAGS) -o $@ $<
sunucu_thread: sunucu_thread.c ortak.h
	$(CC) $(CFLAGS) -o $@ $<
clean:
	rm -f sunucu_epoll sunucu_thread
