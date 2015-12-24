CC?=gcc
CXX?=g++

CFLAGS += -Wall -Wextra -Wno-unused -D_REENTERANT
CXXFLAGS+= -Wall
LDFLAGS+=

#CFLAGS+= -DPC_BUILD

SOURCES=main.c gpio.c log.c serial.c j1772.c display.c rfid.c led.c

OBJECTS=$(SOURCES:.c=.o)

EXECUTABLE=forad

all: $(SOURCES) $(EXECUTABLE)
	cp $(EXECUTABLE) /srv/tftp/

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@ -lpthread

.c.o:
	$(CC) -c $(CFLAGS) $< -o $@

#.cpp.o:
#	$(CXX) -c $(CXXFLAGS) $< -o $@

clean:
	$(RM) *.o $(EXECUTABLE) .stamp_built .stamp_target_installed

.PHONY: clean all
