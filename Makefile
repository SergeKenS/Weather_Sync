CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -I include
LDFLAGS = -lm

OBJETS = src/segment.o src/transmission.o src/checksum.o \
         src/priority.o src/json_writer.o src/statistics.o \
         src/weatherstats_integration.o src/weather_sync.o

.PHONY: all clean test test-unit test-func test-integration doc

all: clean weather_sync weatherstats/weatherstats

weather_sync: $(OBJETS)
	$(CC) $(CFLAGS) -o weather_sync $(OBJETS) $(LDFLAGS)

weatherstats/weatherstats: weatherstats/weatherstats.o
	$(CC) $(CFLAGS) -o weatherstats/weatherstats weatherstats/weatherstats.o $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

weatherstats/weatherstats.o: weatherstats/weatherstats.c
	$(CC) $(CFLAGS) -c $< -o $@

tests/test_unit: tests/test_unit.c src/segment.o src/transmission.o \
                 src/checksum.o src/priority.o src/json_writer.o \
                 src/statistics.o src/weatherstats_integration.o
	$(CC) $(CFLAGS) -o tests/test_unit $^ $(LDFLAGS) -lcunit

clean:
	rm -f src/*.o weather_sync weatherstats/*.o weatherstats/weatherstats
	rm -f tests/test_unit
	rm -f *.html

test: test-unit test-func test-integration

test-unit: tests/test_unit
	./tests/test_unit

test-func: weather_sync
	bats/bats-core/bin/bats tests/test_fonctionnel.bats

test-integration: weather_sync weatherstats/weatherstats
	bats/bats-core/bin/bats tests/test_integration.bats

doc: README.md
	@if command -v pandoc > /dev/null 2>&1; then \
		pandoc README.md -o README.html; \
	else \
		echo "pandoc not installed, skipping doc"; \
	fi
