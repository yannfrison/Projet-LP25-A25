# Dossiers
OBJ_DIR = objects

# Nom de l'exécutable
TARGET = projetLP25

# Sources et objets (exclusion de test_ssh.c)
SRC = $(filter-out test_ssh.c,$(wildcard *.c))
OBJ = $(SRC:%.c=$(OBJ_DIR)/%.o)

# Flags
CFLAGS = -Wall -Wextra -I.
LDFLAGS = -lncurses -lssh

# Cible principale
$(TARGET): $(OBJ)
	gcc -o $(TARGET) $(OBJ) $(LDFLAGS)

# Compilation des objets
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(OBJ_DIR)
	gcc $(CFLAGS) -c $< -o $@

# Nettoyage simple
clean:
	rm -f $(OBJ_DIR)/*.o

# Nettoyage complet
clean-all:
	rm -f $(OBJ_DIR)/*.o $(TARGET)
	rmdir $(OBJ_DIR) 2> /dev/null || true

# Build + run
run: $(TARGET)
	./$(TARGET)

