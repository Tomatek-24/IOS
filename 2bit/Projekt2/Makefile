# Makefile pro IOS projekt 2

# Název výsledného spustitelného souboru
TARGET = proj2

# Soubory se zdrojovým kódem
SRC = proj2.c

# Překladač
CC = gcc

# Překladové volby dle zadání
CFLAGS = -std=gnu99 -Wall -Wextra -Werror -pedantic

# Knihovny potřebné pro semafory, sdílenou paměť atd.
LDFLAGS = -pthread -lrt

# Výchozí pravidlo - kompilace
all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

# Pravidlo pro čištění překladových výstupů
clean:
	rm -f $(TARGET) *.o proj2.out

# Pravidlo pro odevzdání - vytvoření ZIP archivu
zip:
	zip proj2.zip $(SRC) Makefile

.PHONY: all clean zip