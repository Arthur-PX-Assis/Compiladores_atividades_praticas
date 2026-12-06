#include "csmall.h"

// Léxico

static int ler(CodigoFonte *c){
    int ch = fgetc(c->arquivo);
    if (ch == '\n') c->linha++;
    return ch;
}

static int olhar(CodigoFonte *c){
    int ch = ler(c);
    if (ch != EOF){
        ungetc(ch, c->arquivo);
        if (ch == '\n') c->linha--;
    }
    return ch;
}

int abrirCodigoFonte(CodigoFonte *codigo, const char *nome){
    codigo->arquivo = fopen(nome, "r");
    codigo->linha = 1;
    if (!codigo->arquivo){
        fprintf(stderr, "Não foi possível abrir: %s\n", nome);
        return 0;
    }
    return 1;
}

void fecharCodigoFonte(CodigoFonte *codigo){
    if (codigo && codigo->arquivo) fclose(codigo->arquivo);
    if (codigo) codigo->arquivo = NULL;
}

static Token token(TokenType tipo, const char *lex, int linha){
    Token t;
    t.tipo = tipo;
    t.linha = linha;
    snprintf(t.lexema, sizeof(t.lexema), "%s", lex ? lex : "");
    return t;
}

const char *nomeToken(TokenType t){
    static const char *n[] = {
        "FN","MAIN","LET","INT","FLOAT","CHAR","IF","ELSE","WHILE",
        "PRINTLN","RETURN","IDENTIFIER","INT_CONST","FLOAT_CONST",
        "CHAR_LITERAL","FMT_STRING","PLUS","MINUS","MULT","DIV",
        "ASSIGN","EQ","NE","LT","LE","GT","GE","LPAREN","RPAREN",
        "LBRACE","RBRACE","ARROW","COLON","SEMICOLON","COMMA","EOF","INVALID"
    };
    return (t >= TOK_FN && t <= TOK_INVALID) ? n[t] : "UNKNOWN";
}

void erroLexico(int linha, int ch){
    if (isprint((unsigned char)ch))
        fprintf(stderr, "Erro léxico na linha %d: caractere inválido '%c'.\n", linha, ch);
    else
        fprintf(stderr, "Erro léxico na linha %d: caractere inválido.\n", linha);
}

void erroSintatico(int linha, TokenType esperado, TokenType encontrado){
    fprintf(stderr, "Erro sintático na linha %d: esperado %s, encontrado %s.\n",
            linha, nomeToken(esperado), nomeToken(encontrado));
}

void erroSemantico(int linha, const char *msg){
    fprintf(stderr, "Erro semântico na linha %d: %s\n", linha, msg);
}


Token proximoToken(CodigoFonte *c){
    int ch;

    while ((ch = ler(c)) != EOF){
        if (isspace((unsigned char)ch)) continue;

        int linha = c->linha;

        // Comentários de linha
        if (ch == '/' && olhar(c) == '/'){
            while ((ch = ler(c)) != EOF && ch != '\n'){}
            continue;
        }

        // Identificadores e palavras reservadas
        if (isalpha((unsigned char)ch)){
            char s[TAM_LEXEMA];
            size_t n = 0;

            do {
                if (n < sizeof(s) - 1)
                    s[n++] = (char)ch;

                ch = olhar(c);

                if (isalnum((unsigned char)ch) || ch == '_')
                    ch = ler(c);
                else
                    break;

            } while (1);

            s[n] = '\0';

            struct {
                const char *s;
                TokenType t;
            } kw[] = {
                {"fn",TOK_FN},
                {"main",TOK_MAIN},
                {"let",TOK_LET},
                {"int",TOK_INT},
                {"float",TOK_FLOAT},
                {"char",TOK_CHAR},
                {"if",TOK_IF},
                {"else",TOK_ELSE},
                {"while",TOK_WHILE},
                {"println",TOK_PRINTLN},
                {"return",TOK_RETURN}
            };

            for (size_t i = 0; i < sizeof(kw)/sizeof(kw[0]); i++){
                if (!strcmp(s, kw[i].s))
                    return token(kw[i].t, s, linha);
            }

            return token(TOK_IDENTIFIER, s, linha);
        }

        // Números inteiros e decimais
        if (isdigit((unsigned char)ch)){
            char s[TAM_LEXEMA];
            size_t n = 0;
            int fl = 0;

            do {
                if (n < sizeof(s) - 1)
                    s[n++] = (char)ch;

                ch = olhar(c);

                if (isdigit((unsigned char)ch)){
                    ch = ler(c);
                }
                else if (ch == '.' && !fl){
                    fl = 1;
                    ch = ler(c);

                    if (!isdigit((unsigned char)olhar(c))){
                        erroLexico(linha, '.');
                        return token(TOK_INVALID, ".", linha);
                    }
                }
                else {
                    break;
                }

            } while (1);

            s[n] = '\0';

            return token(
                fl ? TOK_FLOAT_CONST : TOK_INT_CONST,
                s,
                linha
            );
        }

        // Literais de caractere
        if (ch == '\''){
            char s[4] = {'\'', 0, 0, 0};

            int v = ler(c);

            if (v == EOF || v == '\n' || v == '\''){
                erroLexico(linha, v);
                return token(TOK_INVALID, "'", linha);
            }

            s[1] = (char)v;

            int end = ler(c);

            if (end != '\''){
                erroLexico(linha, end);
                return token(TOK_INVALID, s, linha);
            }

            s[2] = '\'';

            return token(TOK_CHAR_LITERAL, s, linha);
        }

        // Strings
        if (ch == '"'){
            char s[TAM_LEXEMA];
            size_t n = 0;

            s[n++] = '"';

            int v;

            while ((v = ler(c)) != EOF && v != '"' && v != '\n'){
                if (n < sizeof(s) - 2)
                    s[n++] = (char)v;
            }

            if (v != '"'){
                fprintf(stderr,
                    "Erro léxico na linha %d: string não terminada (esperado '\"').\n",
                    linha
                );

                return token(
                    TOK_INVALID,
                    "string_nao_terminada",
                    linha
                );
            }

            s[n++] = '"';
            s[n] = '\0';

            return token(TOK_FMT_STRING, s, linha);
        }

        // Operadores e delimitadores
        char s[3] = {(char)ch, 0, 0};
        int p;

        switch (ch){
            case '+':
                return token(TOK_PLUS, s, linha);

            case '-':
                if (olhar(c) == '>'){
                    ler(c);
                    return token(TOK_ARROW, "->", linha);
                }
                return token(TOK_MINUS, s, linha);

            case '*':
                return token(TOK_MULT, s, linha);

            case '/':
                return token(TOK_DIV, s, linha);

            case '(':
                return token(TOK_LPAREN, s, linha);

            case ')':
                return token(TOK_RPAREN, s, linha);

            case '{':
                return token(TOK_LBRACE, s, linha);

            case '}':
                return token(TOK_RBRACE, s, linha);

            case ':':
                return token(TOK_COLON, s, linha);

            case ';':
                return token(TOK_SEMICOLON, s, linha);

            case ',':
                return token(TOK_COMMA, s, linha);

            case '=':
            case '!':
            case '<':
            case '>':
                p = olhar(c);

                if (p == '='){
                    ler(c);
                    s[1] = '=';
                    s[2] = '\0';
                }

                if (ch == '=' && s[1] == '=')
                    return token(TOK_EQ, s, linha);

                if (ch == '=')
                    return token(TOK_ASSIGN, s, linha);

                if (ch == '!' && s[1] == '=')
                    return token(TOK_NE, s, linha);

                if (ch == '<' && s[1] == '=')
                    return token(TOK_LE, s, linha);

                if (ch == '<')
                    return token(TOK_LT, s, linha);

                if (ch == '>' && s[1] == '=')
                    return token(TOK_GE, s, linha);

                if (ch == '>')
                    return token(TOK_GT, s, linha);

                break;
        }

        // Caractere inválido
        erroLexico(linha, ch);

        return token(TOK_INVALID, s, linha);
    }

    return token(TOK_EOF, "EOF", c->linha);
}


// Tabela de símbolos

TabelaSimbolos *criarTabela(TabelaSimbolos *anterior){
    TabelaSimbolos *t=calloc(1,sizeof(*t));
    if (!t){ perror("calloc"); exit(EXIT_FAILURE); }
    t->anterior=anterior;
    t->tipo_retorno=TIPO_VOID;
    return t;
}

TabelaSimbolos *destruirTabela(TabelaSimbolos *t){
    if (!t) return NULL;
    TabelaSimbolos *ant=t->anterior;
    EntradaSimbolo *e=t->entradas;
    while(e){
        EntradaSimbolo *p=e->prox;
        for(size_t i=0;i<e->num_call_refs;i++){
            FunctionRegister *r=e->call_refs[i];
            if(r){
                for(int j=0;j<r->num_args;j++) free(r->args[j]);
                free(r->args); free(r);
            }
        }
        free(e->call_refs); free(e); e=p;
    }
    free(t);
    return ant;
}

int inserirSimboloDetalhado(TabelaSimbolos *t,const char *lex,TipoDado tipo,
                            int linha,int param,int pos,int func){
    if (!t || !lex) return 0;
    for(EntradaSimbolo *e=t->entradas;e;e=e->prox)
        if(!strcmp(e->lexema,lex)) return 0;
    EntradaSimbolo *e=calloc(1,sizeof(*e));
    if(!e){ perror("calloc"); exit(EXIT_FAILURE); }
    snprintf(e->lexema,sizeof(e->lexema),"%s",lex);
    e->tipo=tipo; e->linha=linha; e->is_param=param;
    e->pos_param=pos; e->eh_funcao=func;
    e->prox=t->entradas; t->entradas=e;
    return 1;
}

int inserirSimbolo(TabelaSimbolos *t,const char *lex,TipoDado tipo,int linha){
    return inserirSimboloDetalhado(t,lex,tipo,linha,0,-1,0);
}

EntradaSimbolo *buscarSimbolo(TabelaSimbolos *t,const char *lex){
    for(;t;t=t->anterior)
        for(EntradaSimbolo *e=t->entradas;e;e=e->prox)
            if(!strcmp(e->lexema,lex)) return e;
    return NULL;
}

void registrarReferenciaChamada(EntradaSimbolo *s,FunctionRegister *r){
    if(!s || !r) return;
    FunctionRegister **v=realloc(s->call_refs,(s->num_call_refs+1)*sizeof(*v));
    if(!v){ perror("realloc"); exit(EXIT_FAILURE); }
    s->call_refs=v; s->call_refs[s->num_call_refs++]=r;
}

void imprimirTabelaSimbolos(const TabelaSimbolos *t,FILE *out){
    if(!t || !out) return;
    fprintf(out,"Tabela da função %s (retorno: %d)\n",t->nome_funcao,t->tipo_retorno);
    for(const EntradaSimbolo *e=t->entradas;e;e=e->prox)
        fprintf(out,"  %-16s tipo=%d parametro=%d pos=%d funcao=%d chamadas=%zu\n",
                e->lexema,e->tipo,e->is_param,e->pos_param,e->eh_funcao,e->num_call_refs);
}

// ASA

Astnode *criarNoAst(NodeType tipo,TipoDado dado,const char *lex,int linha){
    Astnode *n=calloc(1,sizeof(*n));
    if(!n){ perror("calloc"); exit(EXIT_FAILURE); }
    n->node_type=tipo; n->data_type=dado; n->linha=linha;
    if(lex) snprintf(n->lexema,sizeof(n->lexema),"%s",lex);
    n->tipo_retorno=TIPO_VOID;
    return n;
}

int adicionarFilhoAst(Astnode *pai,Astnode *filho){
    if(!pai || !filho) return 0;
    Astnode **v=realloc(pai->children,(size_t)(pai->num_children+1)*sizeof(*v));
    if(!v) return 0;
    pai->children=v; pai->children[pai->num_children++]=filho;
    return 1;
}

void destruirAst(Astnode *n){
    if(!n) return;
    for(int i=0;i<n->num_children;i++) destruirAst(n->children[i]);
    free(n->children); free(n->op); free(n->fmt_string); free(n);
}

static const char *nomeNo(NodeType t){
    static const char *n[]={"FunctionNode","RelOp","AritOp","AssignNode","IfNode",
        "WhileNode","PrintNode","ReturnNode","CallNode","Block","IdNode",
        "IntconstNode","FloatconstNode","CharconstNode"};
    return (t>=NODE_FUNCTION && t<=NODE_CHAR_CONST)?n[t]:"Node?";
}

void imprimirAst(const Astnode *n,FILE *out,int nivel){
    if(!n || !out) return;
    for(int i=0;i<nivel;i++) fputs("  ",out);
    fprintf(out,"%s",nomeNo(n->node_type));
    if(n->lexema[0]) fprintf(out," [%s]",n->lexema);
    if(n->op) fprintf(out," op=%s",n->op);
    if(n->fmt_string) fprintf(out," formato=%s",n->fmt_string);
    fprintf(out," tipo=%d linha=%d\n",n->data_type,n->linha);
    for(int i=0;i<n->num_children;i++) imprimirAst(n->children[i],out,nivel+1);
}

void imprimirASAPrograma(const ASAPrograma *asa,FILE *out){
    if(!asa || !out) return;
    for(FuncaoASA *f=asa->funcoes;f;f=f->prox){
        fprintf(out,"FUNÇÃO %s\n",f->nome);
        imprimirAst(f->raiz,out,1);
    }
}

// Parser

static void erro(Parser *p,const char *msg){
    erroSintatico(p->tokenAtual.linha,TOK_IDENTIFIER,p->tokenAtual.tipo);
    if(p->saidaErrosSintaticos) fprintf(p->saidaErrosSintaticos,
        "Linha %d: %s (encontrado %s: %s)\n",p->tokenAtual.linha,msg,
        nomeToken(p->tokenAtual.tipo),p->tokenAtual.lexema);
    p->temErro=p->temErroSintatico=1;
}

void avancarEntrada(Parser *p){
    if(p->posToken < p->numTokens) p->tokenAtual=p->tokens[p->posToken++];
}

int casar(Parser *p, TokenType esperado){
    if (p->tokenAtual.tipo == esperado){
        avancarEntrada(p);
        return 1;
    }

    char msg[160];

    snprintf(msg,sizeof(msg),"esperado %s",
             nomeToken(esperado));

    erroSintatico(p->tokenAtual.linha, esperado,
                  p->tokenAtual.tipo);

    if (p->saidaErrosSintaticos){
        fprintf(p->saidaErrosSintaticos,
                "Linha %d: %s (encontrado %s: %s)\n",
                p->tokenAtual.linha,
                msg,
                nomeToken(p->tokenAtual.tipo),
                p->tokenAtual.lexema);
    }

    p->temErro = p->temErroSintatico = 1;

    return 0;
}

static char *duplicarTexto(const char *s){
    size_t n = strlen(s ? s : "") + 1;
    char *p = malloc(n);
    if (!p){ perror("malloc"); exit(EXIT_FAILURE); }
    memcpy(p, s ? s : "", n);
    return p;
}

static Astnode *novoOp(NodeType t,const char *op,Astnode *a,Astnode *b,int linha){
    Astnode *n=criarNoAst(t,TIPO_ERRO,op,linha);
    n->op=duplicarTexto(op);
    adicionarFilhoAst(n,a); adicionarFilhoAst(n,b);
    return n;
}

static TipoDado parseTipo(Parser *p){
    TipoDado t=TIPO_ERRO;
    if(p->tokenAtual.tipo==TOK_INT) t=TIPO_INT;
    else if(p->tokenAtual.tipo==TOK_FLOAT) t=TIPO_FLOAT;
    else if(p->tokenAtual.tipo==TOK_CHAR) t=TIPO_CHAR;
    else { erro(p,"esperado tipo int, float ou char"); return TIPO_ERRO; }
    avancarEntrada(p); return t;
}

static Astnode *parseExpr(Parser *p);
static Astnode *parseBloco(Parser *p);

static void registrarChamada(Parser *p,const char *nome,Astnode *call){
    if(!p->tabelaAtual) return;
    EntradaSimbolo *s=buscarSimbolo(p->tabelaAtual,nome);
    if(!s){
        inserirSimboloDetalhado(p->tabelaAtual,nome,TIPO_ERRO,call->linha,0,-1,1);
        s=buscarSimbolo(p->tabelaAtual,nome);
    }
    FunctionRegister *r=calloc(1,sizeof(*r));
    snprintf(r->nome,sizeof(r->nome),"%s",nome);
    r->linha=call->linha; r->num_args=call->num_children;
    if(r->num_args) r->args=calloc((size_t)r->num_args,sizeof(char*));
    for(int i=0;i<r->num_args;i++)
        r->args[i]=duplicarTexto(call->children[i]->lexema[0]?call->children[i]->lexema:"<expressao>");
    registrarReferenciaChamada(s,r);
}

static Astnode *parseListaArgs(Parser *p){
    Astnode *container=criarNoAst(NODE_BLOCK,TIPO_VOID,"args",p->tokenAtual.linha);
    if(p->tokenAtual.tipo==TOK_RPAREN) return container;
    do {
        Astnode *arg=parseExpr(p);
        if(arg) adicionarFilhoAst(container,arg);
        if(p->tokenAtual.tipo!=TOK_COMMA) break;
        avancarEntrada(p);
    } while(!p->temErro);
    return container;
}

static Astnode *parseFator(Parser *p){
    Token t=p->tokenAtual;
    if(t.tipo==TOK_IDENTIFIER || t.tipo==TOK_MAIN){
        avancarEntrada(p);
        if(p->tokenAtual.tipo==TOK_LPAREN){
            avancarEntrada(p);
            Astnode *args=parseListaArgs(p);
            casar(p,TOK_RPAREN);
            Astnode *call=criarNoAst(NODE_CALL,TIPO_ERRO,t.lexema,t.linha);
            snprintf(call->nome,sizeof(call->nome),"%s",t.lexema);
            for(int i=0;i<args->num_children;i++) adicionarFilhoAst(call,args->children[i]);
            free(args->children); free(args);
            registrarChamada(p,t.lexema,call);
            return call;
        }
        Astnode *id=criarNoAst(NODE_ID,TIPO_ERRO,t.lexema,t.linha);
        return id;
    }
    if(t.tipo==TOK_INT_CONST || t.tipo==TOK_FLOAT_CONST || t.tipo==TOK_CHAR_LITERAL){
        avancarEntrada(p);
        NodeType nt=t.tipo==TOK_INT_CONST?NODE_INT_CONST:
                    t.tipo==TOK_FLOAT_CONST?NODE_FLOAT_CONST:NODE_CHAR_CONST;
        TipoDado dt=t.tipo==TOK_INT_CONST?TIPO_INT:
                    t.tipo==TOK_FLOAT_CONST?TIPO_FLOAT:TIPO_CHAR;
        return criarNoAst(nt,dt,t.lexema,t.linha);
    }
    if(t.tipo==TOK_LPAREN){
        avancarEntrada(p); Astnode *n=parseExpr(p); casar(p,TOK_RPAREN); return n;
    }
    erro(p,"fator inválido"); return criarNoAst(NODE_INT_CONST,TIPO_ERRO,"?",t.linha);
}

static Astnode *parseTermo(Parser *p){
    Astnode *n=parseFator(p);
    while(p->tokenAtual.tipo==TOK_MULT || p->tokenAtual.tipo==TOK_DIV){
        Token op=p->tokenAtual; avancarEntrada(p);
        n=novoOp(NODE_ARITOP,op.lexema,n,parseFator(p),op.linha);
    }
    return n;
}

static Astnode *parseAdicao(Parser *p){
    Astnode *n=parseTermo(p);
    while(p->tokenAtual.tipo==TOK_PLUS || p->tokenAtual.tipo==TOK_MINUS){
        Token op=p->tokenAtual; avancarEntrada(p);
        n=novoOp(NODE_ARITOP,op.lexema,n,parseTermo(p),op.linha);
    }
    return n;
}

static Astnode *parseRel(Parser *p){
    Astnode *n=parseAdicao(p);
    while(p->tokenAtual.tipo==TOK_LT || p->tokenAtual.tipo==TOK_LE ||
          p->tokenAtual.tipo==TOK_GT || p->tokenAtual.tipo==TOK_GE){
        Token op=p->tokenAtual; avancarEntrada(p);
        n=novoOp(NODE_RELOP,op.lexema,n,parseAdicao(p),op.linha);
    }
    return n;
}

static Astnode *parseExpr(Parser *p){
    Astnode *n=parseRel(p);
    while(p->tokenAtual.tipo==TOK_EQ || p->tokenAtual.tipo==TOK_NE){
        Token op=p->tokenAtual; avancarEntrada(p);
        n=novoOp(NODE_RELOP,op.lexema,n,parseRel(p),op.linha);
    }
    return n;
}

static void parseDeclaracao(Parser *p){
    int linha=p->tokenAtual.linha;
    casar(p,TOK_LET);
    char nomes[128][TAM_LEXEMA]; int linhas[128]; int qtd=0;
    if(p->tokenAtual.tipo!=TOK_IDENTIFIER){ erro(p,"esperado identificador na declaração"); return; }
    do {
        if(qtd<128){
            snprintf(nomes[qtd],TAM_LEXEMA,"%s",p->tokenAtual.lexema);
            linhas[qtd++]=p->tokenAtual.linha;
        }
        casar(p,TOK_IDENTIFIER);
        if(p->tokenAtual.tipo!=TOK_COMMA) break;
        avancarEntrada(p);
    } while(!p->temErro);
    casar(p,TOK_COLON);
    TipoDado tipo=parseTipo(p);
    casar(p,TOK_SEMICOLON);
    for(int i=0;i<qtd;i++){
        if(!inserirSimboloDetalhado(p->tabelaAtual,nomes[i],tipo,linhas[i],0,-1,0)){
            char m[512]; snprintf(m,sizeof(m),"Identificador '%s' redeclarado na função '%s'.",
                                  nomes[i],p->funcaoAtual->nome);
            erroSemantico(linha,m); p->temErroSemantico=1;
            if(p->saidaErrosSemanticos) fprintf(p->saidaErrosSemanticos,"Linha %d: %s\n",linha,m);
        }
    }
}

static Astnode *parseComando(Parser *p){
    Token t=p->tokenAtual;
    if(t.tipo==TOK_IDENTIFIER){
        avancarEntrada(p);
        if(p->tokenAtual.tipo==TOK_ASSIGN){
            avancarEntrada(p);
            Astnode *rhs=parseExpr(p);
            casar(p,TOK_SEMICOLON);
            Astnode *lhs=criarNoAst(NODE_ID,TIPO_ERRO,t.lexema,t.linha);
            Astnode *n=criarNoAst(NODE_ASSIGN,TIPO_VOID,"=",t.linha);
            adicionarFilhoAst(n,lhs); adicionarFilhoAst(n,rhs);
            return n;
        }
        if(p->tokenAtual.tipo==TOK_LPAREN){
            avancarEntrada(p); Astnode *args=parseListaArgs(p); casar(p,TOK_RPAREN);
            casar(p,TOK_SEMICOLON);
            Astnode *n=criarNoAst(NODE_CALL,TIPO_ERRO,t.lexema,t.linha);
            snprintf(n->nome,sizeof(n->nome),"%s",t.lexema);
            for(int i=0;i<args->num_children;i++) adicionarFilhoAst(n,args->children[i]);
            free(args->children); free(args);
            registrarChamada(p,t.lexema,n);
            return n;
        }
        erro(p,"após identificador, esperado '=' ou '('");
        return NULL;
    }
    if(t.tipo==TOK_IF){
        avancarEntrada(p); Astnode *cond=parseExpr(p); Astnode *yes=parseBloco(p);
        Astnode *n=criarNoAst(NODE_IF,TIPO_VOID,"if",t.linha);
        adicionarFilhoAst(n,cond); adicionarFilhoAst(n,yes);
        if(p->tokenAtual.tipo==TOK_ELSE){
            avancarEntrada(p);
            Astnode *no=parseComando(p);
            if(no) adicionarFilhoAst(n,no);
        }
        return n;
    }
    if(t.tipo==TOK_WHILE){
        avancarEntrada(p); Astnode *cond=parseExpr(p); Astnode *body=parseBloco(p);
        Astnode *n=criarNoAst(NODE_WHILE,TIPO_VOID,"while",t.linha);
        adicionarFilhoAst(n,cond); adicionarFilhoAst(n,body); return n;
    }
    if(t.tipo==TOK_LBRACE) return parseBloco(p);
    if(t.tipo==TOK_RETURN){
        avancarEntrada(p); Astnode *e=parseExpr(p); casar(p,TOK_SEMICOLON);
        Astnode *n=criarNoAst(NODE_RETURN,TIPO_VOID,"return",t.linha);
        adicionarFilhoAst(n,e); return n;
    }
    if(t.tipo==TOK_PRINTLN){
        avancarEntrada(p); casar(p,TOK_LPAREN);
        Token fmt=p->tokenAtual; casar(p,TOK_FMT_STRING);
        Astnode *n=criarNoAst(NODE_PRINT,TIPO_VOID,"println",t.linha);
        n->fmt_string=duplicarTexto(fmt.lexema);
        if(p->tokenAtual.tipo==TOK_COMMA){
            avancarEntrada(p);
            Astnode *args=parseListaArgs(p);
            for(int i=0;i<args->num_children;i++) adicionarFilhoAst(n,args->children[i]);
            free(args->children); free(args);
        }
        casar(p,TOK_RPAREN); casar(p,TOK_SEMICOLON); return n;
    }
    erro(p,"comando inválido"); return NULL;
}

static Astnode *parseBloco(Parser *p){
    Token t=p->tokenAtual;
    casar(p,TOK_LBRACE);
    Astnode *b=criarNoAst(NODE_BLOCK,TIPO_VOID,"Bloco",t.linha);
    while(!p->temErro && p->tokenAtual.tipo!=TOK_RBRACE && p->tokenAtual.tipo!=TOK_EOF){
        if(p->tokenAtual.tipo==TOK_LET) parseDeclaracao(p);
        else {
            Astnode *cmd=parseComando(p);
            if(cmd) adicionarFilhoAst(b,cmd);
        }
    }
    casar(p,TOK_RBRACE);
    return b;
}

static void adicionarFuncao(Parser *p,FuncaoASA *f){
    if(!p->asa.funcoes) p->asa.funcoes=f;
    else {
        FuncaoASA *q=p->asa.funcoes;
        while(q->prox) q=q->prox;
        q->prox=f;
    }
    p->asa.num_funcoes++;
}

static void parseFuncao(Parser *p){
    casar(p,TOK_FN);
    Token nome=p->tokenAtual;
    if(nome.tipo!=TOK_IDENTIFIER && nome.tipo!=TOK_MAIN){ erro(p,"esperado nome de função"); return; }
    avancarEntrada(p);
    for(FuncaoASA *q=p->asa.funcoes;q;q=q->prox)
        if(!strcmp(q->nome,nome.lexema)){
            char m[256]; snprintf(m,sizeof(m),"Função '%s' definida mais de uma vez.",nome.lexema);
            erroSemantico(nome.linha,m); p->temErroSemantico=1;
        }

    FuncaoASA *f=calloc(1,sizeof(*f));
    snprintf(f->nome,sizeof(f->nome),"%s",nome.lexema);
    f->tabela=criarTabela(NULL);
    snprintf(f->tabela->nome_funcao,sizeof(f->tabela->nome_funcao),"%s",nome.lexema);
    f->tabela->tipo_retorno=TIPO_VOID;
    p->funcaoAtual=f; p->tabelaAtual=f->tabela;

    casar(p,TOK_LPAREN);
    int pos=0;
    if(p->tokenAtual.tipo!=TOK_RPAREN){
        do {
            Token id=p->tokenAtual;
            casar(p,TOK_IDENTIFIER); casar(p,TOK_COLON);
            TipoDado tipo=parseTipo(p);
            if(!inserirSimboloDetalhado(p->tabelaAtual,id.lexema,tipo,id.linha,1,pos++,0)){
                char m[256]; snprintf(m,sizeof(m),"Parâmetro '%s' redeclarado.",id.lexema);
                erroSemantico(id.linha,m); p->temErroSemantico=1;
            }
            if(p->tokenAtual.tipo!=TOK_COMMA) break;
            avancarEntrada(p);
        } while(!p->temErro);
    }
    casar(p,TOK_RPAREN);
    if(p->tokenAtual.tipo==TOK_ARROW){
        avancarEntrada(p);
        f->tabela->tipo_retorno=parseTipo(p);
    }
    f->raiz=criarNoAst(NODE_FUNCTION,f->tabela->tipo_retorno,nome.lexema,nome.linha);
    snprintf(f->raiz->nome,sizeof(f->raiz->nome),"%s",nome.lexema);
    f->raiz->tipo_retorno=f->tabela->tipo_retorno;
    Astnode *body=parseBloco(p);
    adicionarFilhoAst(f->raiz,body);
    adicionarFuncao(p,f);
    p->funcaoAtual=NULL; p->tabelaAtual=NULL;
}

// Semântica

static void semErro(FILE *out,int linha,const char *fmt,...){
    va_list ap; va_start(ap,fmt);
    fprintf(stderr,"Erro semântico na linha %d: ",linha);
    vfprintf(stderr,fmt,ap); fputc('\n',stderr);
    if(out){
        fprintf(out,"Linha %d: ",linha);
        va_list cp; va_start(cp,fmt); vfprintf(out,fmt,cp); va_end(cp);
        fputc('\n',out);
    }
    va_end(ap);
}

static FuncaoASA *buscarFuncao(Parser *p,const char *nome){
    for(FuncaoASA *f=p->asa.funcoes;f;f=f->prox)
        if(!strcmp(f->nome,nome)) return f;
    return NULL;
}

static TipoDado verificarNo(Parser *p,Astnode *n,TabelaSimbolos *tab,TipoDado retorno){
    if(!n) return TIPO_ERRO;
    switch(n->node_type){
        case NODE_ID: {
            EntradaSimbolo *s=buscarSimbolo(tab,n->lexema);
            if(!s || s->eh_funcao){
                semErro(p->saidaErrosSemanticos,n->linha,"Variável '%s' utilizada sem declaração.",n->lexema);
                p->temErroSemantico=1; return TIPO_ERRO;
            }
            if(n->linha < s->linha){
                semErro(p->saidaErrosSemanticos,n->linha,"Variável '%s' utilizada antes da declaração.",n->lexema);
                p->temErroSemantico=1; return TIPO_ERRO;
            }
            n->data_type=s->tipo; return s->tipo;
        }
        case NODE_INT_CONST: n->data_type=TIPO_INT; return TIPO_INT;
        case NODE_FLOAT_CONST: n->data_type=TIPO_FLOAT; return TIPO_FLOAT;
        case NODE_CHAR_CONST: n->data_type=TIPO_CHAR; return TIPO_CHAR;
        case NODE_ARITOP: {
            TipoDado a=verificarNo(p,n->children[0],tab,retorno);
            TipoDado b=verificarNo(p,n->children[1],tab,retorno);
            if(a==TIPO_ERRO || b==TIPO_ERRO) return TIPO_ERRO;
            if(a!=b || a==TIPO_CHAR || a==TIPO_VOID){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "Operandos incompatíveis para '%s' (tipos %d e %d).",n->op,a,b);
                p->temErroSemantico=1; return TIPO_ERRO;
            }
            n->data_type=a; return a;
        }
        case NODE_RELOP: {
            TipoDado a=verificarNo(p,n->children[0],tab,retorno);
            TipoDado b=verificarNo(p,n->children[1],tab,retorno);
            if(a==TIPO_ERRO || b==TIPO_ERRO) return TIPO_ERRO;
            if(a!=b || a==TIPO_VOID){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "Operandos incompatíveis para comparação '%s' (tipos %d e %d).",n->op,a,b);
                p->temErroSemantico=1; return TIPO_ERRO;
            }
            n->data_type=TIPO_INT; return TIPO_INT;
        }
        case NODE_ASSIGN: {
            Astnode *id=n->children[0];
            EntradaSimbolo *s=buscarSimbolo(tab,id->lexema);
            TipoDado rhs=verificarNo(p,n->children[1],tab,retorno);
            if(!s || s->eh_funcao){
                semErro(p->saidaErrosSemanticos,id->linha,"Variável '%s' não declarada.",id->lexema);
                p->temErroSemantico=1; return TIPO_ERRO;
            }
            if(rhs!=TIPO_ERRO && rhs!=s->tipo){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "Atribuição incompatível para '%s': destino tipo %d, expressão tipo %d.",
                        id->lexema,s->tipo,rhs);
                p->temErroSemantico=1;
            }
            return s->tipo;
        }
        case NODE_CALL: {
            FuncaoASA *f=buscarFuncao(p,n->nome);
            if(!f){
                for(int i=0;i<n->num_children;i++) verificarNo(p,n->children[i],tab,retorno);
                semErro(p->saidaErrosSemanticos,n->linha,"Função '%s' chamada mas não definida.",n->nome);
                p->temErroSemantico=1; return TIPO_ERRO;
            }
            int params=0;
            for(EntradaSimbolo *s=f->tabela->entradas;s;s=s->prox) if(s->is_param) params++;
            if(params!=n->num_children){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "Função '%s' espera %d argumento(s), mas recebeu %d.",
                        n->nome,params,n->num_children);
                p->temErroSemantico=1;
            }
            for(int i=0;i<n->num_children;i++){
                TipoDado at=verificarNo(p,n->children[i],tab,retorno);
                EntradaSimbolo *param=NULL;
                for(EntradaSimbolo *s=f->tabela->entradas;s;s=s->prox)
                    if(s->is_param && s->pos_param==i){ param=s; break; }
                if(param && at!=TIPO_ERRO && at!=param->tipo){
                    semErro(p->saidaErrosSemanticos,n->linha,
                            "Argumento %d incompatível na chamada de '%s' (esperado tipo %d, recebido %d).",
                            i+1,n->nome,param->tipo,at);
                    p->temErroSemantico=1;
                }
            }
            n->data_type=f->tabela->tipo_retorno;
            return n->data_type;
        }
        case NODE_IF: case NODE_WHILE: {
            TipoDado cond=verificarNo(p,n->children[0],tab,retorno);
            if(n->children[0]->node_type!=NODE_RELOP){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "A condição de %s deve ser uma expressão relacional.",
                        n->node_type==NODE_IF?"if":"while");
                p->temErroSemantico=1;
            }
            for(int i=1;i<n->num_children;i++) verificarNo(p,n->children[i],tab,retorno);
            (void)cond; return TIPO_VOID;
        }
        case NODE_RETURN: {
            TipoDado t=verificarNo(p,n->children[0],tab,retorno);
            if(retorno==TIPO_VOID || (t!=TIPO_ERRO && t!=retorno)){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "Tipo de retorno incompatível: função espera %d e expressão retorna %d.",
                        retorno,t);
                p->temErroSemantico=1;
            }
            return t;
        }
        case NODE_PRINT: {
            int marcadores=0;
            if(n->fmt_string){
                const char *q=n->fmt_string;
                while((q=strstr(q,"{}"))!=NULL){ marcadores++; q+=2; }
            }
            if(marcadores!=n->num_children){
                semErro(p->saidaErrosSemanticos,n->linha,
                        "String de println possui %d marcador(es){}, mas foram informados %d argumento(s).",
                        marcadores,n->num_children);
                p->temErroSemantico=1;
            }
            for(int i=0;i<n->num_children;i++){
                TipoDado t=verificarNo(p,n->children[i],tab,retorno);
                if(t==TIPO_VOID){
                    semErro(p->saidaErrosSemanticos,n->linha,"println não pode imprimir expressão void.");
                    p->temErroSemantico=1;
                }
            }
            return TIPO_VOID;
        }
        case NODE_BLOCK:
            for(int i=0;i<n->num_children;i++) verificarNo(p,n->children[i],tab,retorno);
            return TIPO_VOID;
        case NODE_FUNCTION:
            if(n->num_children) verificarNo(p,n->children[0],tab,n->tipo_retorno);
            return TIPO_VOID;
    }
    return TIPO_ERRO;
}

static Parser *parserSemanticaAtual = NULL;

TipoDado verificarTiposAst(Astnode *no,TabelaSimbolos *tab,FILE *out){
    if(!no || !tab || !parserSemanticaAtual) return TIPO_ERRO;
    FILE *anterior = parserSemanticaAtual->saidaErrosSemanticos;
    if(out) parserSemanticaAtual->saidaErrosSemanticos = out;
    TipoDado tipo = verificarNo(parserSemanticaAtual,no,tab,tab->tipo_retorno);
    parserSemanticaAtual->saidaErrosSemanticos = anterior;
    return tipo;
}

void analisarSemantica(Parser *p){
    parserSemanticaAtual=p;
    for(FuncaoASA *f=p->asa.funcoes;f;f=f->prox)
        verificarNo(p,f->raiz,f->tabela,f->tabela->tipo_retorno);
}

// Integração

char *novoTemporario(Parser *p){
    char *s=malloc(TAM_LEXEMA);
    if(!s){ perror("malloc"); exit(EXIT_FAILURE); }
    snprintf(s,TAM_LEXEMA,"t%u",++p->contadorTemporarios); return s;
}
char *novoRotulo(Parser *p){
    char *s=malloc(TAM_LEXEMA);
    if(!s){ perror("malloc"); exit(EXIT_FAILURE); }
    snprintf(s,TAM_LEXEMA,"L%u",++p->contadorRotulos); return s;
}
void emitir(Parser *p,const char *fmt,...){
    if(!p || !p->saidaTac) return;
    va_list ap; va_start(ap,fmt); vfprintf(p->saidaTac,fmt,ap); va_end(ap);
    fputc('\n',p->saidaTac);
}

int analisarPrograma(Parser *p){
    p->temErro=p->temErroLexico=p->temErroSintatico=p->temErroSemantico=0;
    p->numTokens=0; p->posToken=0; p->asa.funcoes=NULL; p->asa.num_funcoes=0;
    size_t cap=128;
    p->tokens=malloc(cap*sizeof(Token));
    if(!p->tokens) return 0;
    Token t;
    do {
        t=proximoToken(p->codigo);
        if(t.tipo==TOK_INVALID) p->temErroLexico=1;
        if(p->numTokens==cap){
            cap*=2; Token *v=realloc(p->tokens,cap*sizeof(Token));
            if(!v){ free(p->tokens); return 0; } p->tokens=v;
        }
        p->tokens[p->numTokens++]=t;
    } while(t.tipo!=TOK_EOF);
    
    if (p->temErroLexico){
        free(p->tokens);
        p->tokens = NULL;
        p->numTokens = p->posToken = 0;
        return 0;
    }

    p->posToken=0; avancarEntrada(p);
    while(!p->temErro && p->tokenAtual.tipo!=TOK_EOF){
        if(p->tokenAtual.tipo!=TOK_FN){ erro(p,"programa deve conter definições iniciadas por fn"); break; }
        parseFuncao(p);
    }

    if(!p->temErroSintatico && p->asa.num_funcoes==0){
        fprintf(stderr,"Erro sintático: programa sem funções.\n");
        p->temErroSintatico=1;
    }

    if(p->saidaTabelas)
        for(FuncaoASA *f=p->asa.funcoes;f;f=f->prox) imprimirTabelaSimbolos(f->tabela,p->saidaTabelas);
    if(p->saidaASA) imprimirASAPrograma(&p->asa,p->saidaASA);

    if(!p->temErroSintatico) analisarSemantica(p);

    int sucesso=!p->temErroSintatico && !p->temErroLexico && !p->temErroSemantico;
    free(p->tokens); p->tokens=NULL; p->numTokens=p->posToken=0;
    return sucesso;
}