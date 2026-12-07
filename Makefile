CC ?= cc
CFLAGS ?= -g
LDLIBS += -lglut -lGLU -lGL

SOURCES := viewport.c draw.c ec_demo_1.c
HEADERS := draw.h ec_demo_1.h

.PHONY: all clean

all: ec_demo

ec_demo: $(SOURCES) $(HEADERS) Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

clean:
	$(RM) ec_demo
