CС?=gcc
CXX?=g++

CFLAGS+= -Wall
#CFLAGS+= -Wextra
CXXFLAGS+= -Wall
LDFLAGS+=

SOURCES=main.c gpio.c log.c

OBJECTS=$(SOURCES:.c=.o)

EXECUTABLE=forad

all: $(SOURCES) $(EXECUTABLE)

$(EXECUTABLE): $(OBJECTS)
	$(CС) $(LDFLAGS) $(OBJECTS) -o $@

.c.o:
	$(CС) -c $(CFLAGS) $< -o $@

#.cpp.o:
#	$(CXX) -c $(CXXFLAGS) $< -o $@

clean:
	$(RM) *.o $(EXECUTABLE)

.PHONY: clean all
