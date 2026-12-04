CC      = gcc
CFLAGS  = -Wall -Wextra -Iinclude
LDLIBS  = -lyaml

SRCS    = src/main.c src/config.c src/container.c
OBJS    = $(SRCS:.c=.o)

inceptainer: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) inceptainer

.PHONY: clean