CC     = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
SRC    = src/mt.c src/maquina_uart.c src/crc8.c src/main.c
HDR    = src/mt.h src/protocolo.h
BIN    = uart_mt

all: $(BIN)

$(BIN): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC)

run: $(BIN)
	./$(BIN)

clean:
	rm -f $(BIN) src/*.o

.PHONY: all run clean