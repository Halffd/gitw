CC = clang
CFLAGS = -Wall -Wextra -pedantic -std=gnu99
OBJS = gitw_main.o rules.o override.o log.o message.o suffix.o exceptions.o gitw.o
TARGET = gitw

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

gitw_main.o: gitw_main.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

rules.o: rules.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

override.o: override.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

log.o: log.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

message.o: message.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

suffix.o: suffix.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

exceptions.o: exceptions.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

gitw.o: gitw.c gitw.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

install: $(TARGET)
	sudo ./$(TARGET) --install

uninstall:
	sudo ./$(TARGET) --uninstall
