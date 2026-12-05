CC      = gcc
CFLAGS  = -Wall -Wextra -Iinclude
LDLIBS  = -lyaml

SRCS    = src/main.c src/config.c src/container.c src/rootfs.c \
          src/ns_uts.c src/ns_mnt.c
OBJS    = $(SRCS:.c=.o)

inceptainer: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) inceptainer

.PHONY: clean