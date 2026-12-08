CC = gcc
CFLAGS = -Wall -Wextra -pthread -O1 -g -D_GNU_SOURCE -Ibackend/include
SRC = $(wildcard backend/src/*.c)

race2fix: $(SRC) $(wildcard backend/include/*.h)
	$(CC) $(CFLAGS) $(SRC) -o $@
race2fix_tsan: $(SRC) $(wildcard backend/include/*.h)
	$(CC) $(CFLAGS) -fsanitize=thread $(SRC) -o $@
test: race2fix
	bash scripts/test_all.sh
tsan: race2fix_tsan
	bash scripts/run_tsan.sh
clean:
	rm -f race2fix race2fix_tsan

race2fix_bridge: backend/bridge/bridge.c
	$(CC) $(CFLAGS) $< -o $@
web: race2fix race2fix_tsan race2fix_bridge
	./race2fix_bridge
helgrind: race2fix
	bash scripts/run_helgrind.sh
