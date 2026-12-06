CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g
TARGET = compilador
SRCS = main.c csmall.c

# lexico_01_caractere_invalido
# lexico_02_float_malformado
# lexico_03_string_nao_terminada
# sintatico_01_ponto_virgula_ausente
# sintatico_02_expressao_incompleta
# sintatico_03_bloco_nao_fechado
# semantico_01_variavel_nao_declarada
# semantico_02_incompatibilidade_de_tipos
# semantico_03_quantidade_de_argumentos

ARQ ?= testes/semantico_03_quantidade_de_argumentos.csmall

.PHONY: run clean

run: clean
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)
	./$(TARGET) $(ARQ)

clean:
	rm -f $(TARGET) *.tac