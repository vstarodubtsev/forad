CС?=gcc
CXX?=g++

CFLAGS+= -Wall -Wno-unused -D_REENTERANT
CFLAGS+= -Wextra
CXXFLAGS+= -Wall
LDFLAGS+=

#CFLAGS+= -DPC_BUILD

SOURCES=main.c gpio.c log.c serial.c j1772.c

OBJECTS=$(SOURCES:.c=.o)

EXECUTABLE=forad

all: $(SOURCES) $(EXECUTABLE)

$(EXECUTABLE): $(OBJECTS)
	$(CС) $(LDFLAGS) $(OBJECTS) -o $@ -lpthread

.c.o:
	$(CС) -c $(CFLAGS) $< -o $@

#.cpp.o:
#	$(CXX) -c $(CXXFLAGS) $< -o $@

clean:
	$(RM) *.o $(EXECUTABLE)

.PHONY: clean all
