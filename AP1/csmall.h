#ifndef CSMALL_H
#define CSMALL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#define TAM_LEXEMA 128

typedef enum{
    TOK_FN, TOK_MAIN, TOK_LET, TOK_INT, TOK_FLOAT, TOK_CHAR,
    TOK_IF, TOK_ELSE, TOK_WHILE, TOK_PRINTLN, TOK_RETURN,
    TOK_IDENTIFIER, TOK_INT_CONST, TOK_FLOAT_CONST, TOK_CHAR_LITERAL,
    TOK_FMT_STRING,
    TOK_PLUS, TOK_MINUS, TOK_MULT, TOK_DIV,
    TOK_ASSIGN, TOK_EQ, TOK_NE, TOK_LT, TOK_LE, TOK_GT, TOK_GE,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE,
    TOK_ARROW, TOK_COLON, TOK_SEMICOLON, TOK_COMMA,
    TOK_EOF, TOK_INVALID
} TokenType;

typedef struct{
    TokenType tipo;
    char lexema[TAM_LEXEMA];
    int linha;
} Token;

typedef struct{
    FILE *arquivo;
    int linha;
} CodigoFonte;

typedef enum{
    TIPO_ERRO = -1,
    TIPO_INT = 0,
    TIPO_FLOAT = 1,
    TIPO_CHAR = 2,
    TIPO_VOID = 3
} TipoDado;

typedef TipoDado DataTypes;

typedef struct FunctionRegister FunctionRegister;

typedef struct EntradaSimbolo{
    char lexema[TAM_LEXEMA];
    TipoDado tipo;
    int linha;
    int is_param;
    int pos_param;
    int eh_funcao;
    FunctionRegister **call_refs;
    size_t num_call_refs;
    struct EntradaSimbolo *prox;
} EntradaSimbolo;

typedef struct TabelaSimbolos{
    EntradaSimbolo *entradas;
    struct TabelaSimbolos *anterior;
    char nome_funcao[TAM_LEXEMA];
    TipoDado tipo_retorno;
} TabelaSimbolos;

typedef struct{
    TipoDado tipo;
    char operando[TAM_LEXEMA];
} ResultadoExpressao;

typedef enum{
    NODE_FUNCTION, NODE_RELOP, NODE_ARITOP, NODE_ASSIGN,
    NODE_IF, NODE_WHILE, NODE_PRINT, NODE_RETURN, NODE_CALL,
    NODE_BLOCK, NODE_ID, NODE_INT_CONST, NODE_FLOAT_CONST,
    NODE_CHAR_CONST
} NodeType;

typedef struct Astnode{
    NodeType node_type;
    struct Astnode **children;
    int num_children;
    TipoDado data_type;
    char *op;
    char lexema[TAM_LEXEMA];
    int linha;
    char nome[TAM_LEXEMA];
    char *fmt_string;
    TipoDado tipo_retorno;
} Astnode;

struct FunctionRegister{
    char nome[TAM_LEXEMA];
    int num_args;
    char **args;
    int linha;
};

typedef struct FuncaoASA{
    char nome[TAM_LEXEMA];
    Astnode *raiz;
    TabelaSimbolos *tabela;
    FunctionRegister *chamadas;
    size_t num_chamadas;
    struct FuncaoASA *prox;
} FuncaoASA;

typedef struct{
    FuncaoASA *funcoes;
    size_t num_funcoes;
} ASAPrograma;

typedef struct{
    CodigoFonte *codigo;
    Token tokenAtual;
    Token *tokens;
    size_t numTokens;
    size_t posToken;
    TabelaSimbolos *tabelaAtual;
    FILE *saidaTac;
    FILE *saidaErrosSintaticos;
    FILE *saidaErrosSemanticos;
    FILE *saidaTabelas;
    FILE *saidaASA;
    int temErro;
    int temErroLexico;
    int temErroSintatico;
    int temErroSemantico;
    unsigned contadorTemporarios;
    unsigned contadorRotulos;
    ASAPrograma asa;
    FuncaoASA *funcaoAtual;
} Parser;

// Fonte e léxico
int abrirCodigoFonte(CodigoFonte *codigo, const char *nomeArquivo);
void fecharCodigoFonte(CodigoFonte *codigo);
Token proximoToken(CodigoFonte *codigo);
const char *nomeToken(TokenType tipo);
void erroLexico(int linha, int caractere);
void erroSintatico(int linha, TokenType esperado, TokenType encontrado);
void erroSemantico(int linha, const char *mensagem);

// Tabela de símbolos
TabelaSimbolos *criarTabela(TabelaSimbolos *anterior);
TabelaSimbolos *destruirTabela(TabelaSimbolos *tabela);
int inserirSimbolo(TabelaSimbolos *tabela, const char *lexema,
                   TipoDado tipo, int linha);
int inserirSimboloDetalhado(TabelaSimbolos *tabela, const char *lexema,
                            TipoDado tipo, int linha, int is_param,
                            int pos_param, int eh_funcao);
EntradaSimbolo *buscarSimbolo(TabelaSimbolos *tabela, const char *lexema);
void registrarReferenciaChamada(EntradaSimbolo *simbolo,
                                FunctionRegister *chamada);
void imprimirTabelaSimbolos(const TabelaSimbolos *tabela, FILE *saida);

// ASA
Astnode *criarNoAst(NodeType tipo, TipoDado tipoDado,
                    const char *lexema, int linha);
int adicionarFilhoAst(Astnode *pai, Astnode *filho);
void destruirAst(Astnode *no);
void imprimirAst(const Astnode *no, FILE *saida, int nivel);
void imprimirASAPrograma(const ASAPrograma *asa, FILE *saida);

// Parser e semântica
int analisarPrograma(Parser *parser);
void avancarEntrada(Parser *parser);
int casar(Parser *parser, TokenType esperado);
void analisarSemantica(Parser *parser);
TipoDado verificarTiposAst(Astnode *no, TabelaSimbolos *tabela,
                           FILE *saidaErros);

// Auxiliares
char *novoTemporario(Parser *parser);
char *novoRotulo(Parser *parser);
void emitir(Parser *parser, const char *formato, ...);

#endif
