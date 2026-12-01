CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -pthread
all: isochron-agent
isochron-agent: agent.c
	$(CC) $(CFLAGS) -o $@ $<
qnx:
	qcc -Vgcc_ntox86_64 -O2 -Wall -Wextra -o isochron-agent-qnx agent.c
clean:
	rm -f isochron-agent isochron-agent-qnx
.PHONY: all qnx clean
