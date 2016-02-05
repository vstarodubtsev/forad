CC?=gcc

CFLAGS += -Wall -Wextra -Wno-unused -D_REENTERANT -D__GNU__
LDFLAGS+=

#CFLAGS+= -DPC_BUILD

SOURCES = main.c gpio.c log.c serial.c j1772.c display.c rfid.c led.c \
          factory.c utils.c white_list.c options.c

#gSOAP common sources
SOURCES+= stdsoap2.c soapC.c
#gSOAP client sources
SOURCES+= soapClient.c cs_client.c cs_sched.c
#gSOAP server sources
SOURCES+= soapServer.c cp_server.c

OBJECTS=$(SOURCES:.c=.o)

EXECUTABLE=forad

all: $(SOURCES) $(EXECUTABLE)
	cp $(EXECUTABLE) /srv/tftp/

$(EXECUTABLE): $(OBJECTS) ocpp12.nsmap
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@ -lpthread -lrt

.c.o:
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	$(RM) *.o $(EXECUTABLE) .stamp_built .stamp_target_installed

.PHONY: clean all
