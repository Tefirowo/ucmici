CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -g
OBJS = main.o catalogo.o ordenamiento.o busqueda.o

catalogo: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJS) catalogo
