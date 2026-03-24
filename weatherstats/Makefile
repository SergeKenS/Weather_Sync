# Tools
BATS = bats/bats-core/bin/bats
CC = gcc
OPTIONS = -std=c11 -DNDEBUG -Wall -Wextra

TESTS_DIR = tests
EXE = weatherstats

OBJS = weatherstats.o

.PHONY: all clean test help update-stations html

# ======================
# Default target
# ======================

all: $(EXE)
@echo "Build successful: $(EXE)"

# ======================
# Build
# ======================

$(EXE): $(OBJS)
	$(CC) $(OPTIONS) -o $@ $^ -lm

%.o: %.c
	$(CC) $(OPTIONS) -c $<

# ======================
# Update stations
# ======================

update-stations: scripts/fetch_stations.sh
	./scripts/fetch_stations.sh


# ======================
# Test
# ======================

test: $(EXE)
	@echo "Running tests..."
	$(BATS) $(TESTS_DIR)/*.bats

# ======================
# HTML documentation
# ======================

html:README.md
	pandoc README.md -o README.html -c misc/github-pandoc.css

# ======================
# Clean
# ======================

clean:
	rm -f $(EXE) *.o README.html

# ======================
# Help
# ======================

help:
	@echo "Targets:"
	@echo "  make              Build the program"
	@echo "  make test         Run all tests"
	@echo "  make html         Generate HTML documentation from README.md"
	@echo "  make update-stations  Update station database"
	@echo "  make clean        Remove executable and generated files"
