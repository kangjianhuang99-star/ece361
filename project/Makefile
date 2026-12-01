CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
LDLIBS += -lm
OBJECTS = main.o sensor.o fsm.o store.o aux.o report.o status.o bits.o iom361_r4.o

vending: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

main.o iom361_r4.o: iom361_r4.h
sensor.o: sensor.h iom361_r4.h
fsm.o: fsm.h sensor.h
store.o: store.h sensor.h fsm.h
aux.o: aux.h
report.o: report.h
status.o: status.h fsm.h sensor.h bits.h
bits.o: bits.h

.PHONY: test clean
test: tests/test_sensor tests/test_store tests/test_status tests/test_fsm
	./tests/test_sensor
	./tests/test_store
	./tests/test_status
	./tests/test_fsm

tests/test_sensor: tests/test_sensor.c sensor.c sensor.h iom361_r4.c iom361_r4.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_sensor.c sensor.c iom361_r4.c $(LDLIBS)

tests/test_store: tests/test_store.c store.c store.h sensor.h fsm.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_store.c store.c $(LDLIBS)

tests/test_status: tests/test_status.c status.c status.h fsm.h sensor.h bits.c bits.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_status.c status.c bits.c $(LDLIBS)

tests/test_fsm: tests/test_fsm.c fsm.c fsm.h sensor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_fsm.c fsm.c $(LDLIBS)

clean:
	$(RM) vending $(OBJECTS) tests/test_sensor tests/test_store tests/test_status tests/test_fsm
