CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
LDLIBS += -lm
OBJECTS = main.o sensor.o fsm.o store.o aux.o report.o status.o bits.o iom361_r4.o
OBJECTS += scenario.o

vending: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

main.o: iom361_r4.h sensor.h scenario.h fsm.h store.h status.h aux.h report.h
iom361_r4.o: iom361_r4.h
scenario.o: scenario.h
sensor.o: sensor.h iom361_r4.h
fsm.o: fsm.h sensor.h
store.o: store.h sensor.h fsm.h
aux.o: aux.h
report.o: report.h store.h sensor.h fsm.h
status.o: status.h fsm.h sensor.h bits.h
bits.o: bits.h

.PHONY: test clean
test: tests/test_sensor tests/test_store tests/test_status tests/test_fsm tests/test_scenario tests/test_aux tests/test_report tests/vending_sanitized
	sh tests/run_tests.sh

tests/test_sensor: tests/test_sensor.c sensor.c sensor.h iom361_r4.c iom361_r4.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_sensor.c sensor.c iom361_r4.c $(LDLIBS)

tests/test_store: tests/test_store.c store.c store.h sensor.h fsm.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_store.c store.c $(LDLIBS)

tests/test_status: tests/test_status.c status.c status.h fsm.h sensor.h bits.c bits.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_status.c status.c bits.c $(LDLIBS)

tests/test_fsm: tests/test_fsm.c fsm.c fsm.h sensor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_fsm.c fsm.c $(LDLIBS)

tests/test_scenario: tests/test_scenario.c scenario.c scenario.h fsm.c fsm.h sensor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_scenario.c scenario.c fsm.c $(LDLIBS)

tests/test_aux: tests/test_aux.c aux.c aux.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_aux.c aux.c $(LDLIBS)

tests/test_report: tests/test_report.c report.c report.h store.c store.h fsm.c fsm.h sensor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -I. $(LDFLAGS) -o $@ tests/test_report.c report.c store.c fsm.c $(LDLIBS)

tests/vending_sanitized: main.c sensor.c fsm.c store.c status.c bits.c scenario.c aux.c report.c iom361_r4.c sensor.h fsm.h store.h status.h bits.h scenario.h aux.h report.h iom361_r4.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -I. $(LDFLAGS) -o $@ main.c sensor.c fsm.c store.c status.c bits.c scenario.c aux.c report.c iom361_r4.c $(LDLIBS)

clean:
	$(RM) vending $(OBJECTS) tests/test_sensor tests/test_store tests/test_status tests/test_fsm tests/test_scenario tests/test_aux tests/test_report tests/vending_sanitized
