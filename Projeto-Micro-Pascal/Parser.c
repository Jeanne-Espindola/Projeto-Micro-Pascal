#include "Parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantico/Semantico.h"

#define MAX_NOME 64
#define MAX_DECL 1024

static void avancar(Parser* p);
static void erroSintaxe(Parser* p);
static void consumir(Parser* p, TipoDoToken tipoEsperado);

static void programa(Parser* p);
static void secaoVar(Parser* p);
static void declVar(Parser* p);
static TipoSemantico tipo(Parser* p);
static void bloco(Parser* p);
static void listaComandos(Parser* p);
static void comando(Parser* p);
static void atribuicao(Parser* p);
static void iteracao(Parser* p);
static void decisao(Parser* p);
static void escrita(Parser* p);

static TipoSemantico expressao(Parser* p);
static TipoSemantico exprLogica(Parser* p);
static TipoSemantico exprRelacional(Parser* p);
static TipoSemantico exprAditiva(Parser* p);
static TipoSemantico exprMultiplicativa(Parser* p);
static TipoSemantico exprFator(Parser* p);
static TipoSemantico exprBasica(Parser* p);

void parser_init(Parser* p, const char* codigoFonte) {
    p->fonte = codigoFonte;
    p->posicao = 0;
    p->linha = 1;
    inicializarSemantico();
    avancar(p);
}

void parser_analisar(Parser* p) {
    programa(p);
    if (p->tokenAtual.tipo != TOKEN_EOF) {
        erroSintaxe(p);
    }

    if (houveErroSemantico()) {
        printf("Analise semantica: %d erro(s) encontrado(s).\n", totalErrosSemanticos());
    } else {
        printf("Analise semantica concluida sem erros.\n");
    }
}


static void avancar(Parser* p) {
    p->tokenAtual = proximoToken(p->fonte, &p->posicao, &p->linha);
    if (p->tokenAtual.tipo == TOKEN_ERRO) {
        printf("Erro léxico no caracter [%s]\n", p->tokenAtual.texto);
        exit(1);
    }
}

static void erroSintaxe(Parser* p) {
    printf("Erro de sintaxe no token [%s]\n", p->tokenAtual.texto);
    exit(1);
}

static void consumir(Parser* p, TipoDoToken tipoEsperado) {
    if (p->tokenAtual.tipo == tipoEsperado) {
        avancar(p);
    } else {
        erroSintaxe(p);
    }
}


static void programa(Parser* p) {
    consumir(p, TOKEN_PROGRAM);
    consumir(p, TOKEN_IDENTIFICADOR);
    consumir(p, TOKEN_PONTO_VIRGULA);
    secaoVar(p);
    bloco(p);
    consumir(p, TOKEN_PONTO);
}

static void secaoVar(Parser* p) {
    if (p->tokenAtual.tipo == TOKEN_VAR) {
        consumir(p, TOKEN_VAR);
        while (p->tokenAtual.tipo == TOKEN_IDENTIFICADOR) {
            declVar(p);
        }
    }
}

// declVar: guarda os nomes da lista (a, b, c) e so declara na tabela
// depois de ler o tipo, porque o tipo vem depois dos nomes.
static void declVar(Parser* p) {
    char nomes[MAX_DECL][MAX_NOME];
    int linhas[MAX_DECL];
    int n = 0;

    snprintf(nomes[n], MAX_NOME, "%s", p->tokenAtual.texto);
    linhas[n] = p->linha;
    n++;
    consumir(p, TOKEN_IDENTIFICADOR);

    while (p->tokenAtual.tipo == TOKEN_VIRGULA) {
        consumir(p, TOKEN_VIRGULA);
        if (n < MAX_DECL) {
            snprintf(nomes[n], MAX_NOME, "%s", p->tokenAtual.texto);
            linhas[n] = p->linha;
            n++;
        }
        consumir(p, TOKEN_IDENTIFICADOR);
    }

    consumir(p, TOKEN_DOIS_PONTOS);
    TipoSemantico t = tipo(p);

    for (int i = 0; i < n; i++) {
        declararVariavel(nomes[i], t, linhas[i]);
    }

    consumir(p, TOKEN_PONTO_VIRGULA);
}

static TipoSemantico tipo(Parser* p) {
    TipoSemantico t = TIPO_ERRO;
    if (p->tokenAtual.tipo == TOKEN_INTEGER) {
        t = TIPO_INTEGER;
    } else if (p->tokenAtual.tipo == TOKEN_REAL) {
        t = TIPO_REAL;
    } else if (p->tokenAtual.tipo == TOKEN_CHAR) {
        t = TIPO_CHARACTER;
    } else {
        erroSintaxe(p);
    }
    avancar(p);
    return t;
}

static void bloco(Parser* p) {
    consumir(p, TOKEN_BEGIN);
    listaComandos(p);
    consumir(p, TOKEN_END);
}

static void listaComandos(Parser* p) {
    while (p->tokenAtual.tipo == TOKEN_BEGIN ||
           p->tokenAtual.tipo == TOKEN_IDENTIFICADOR ||
           p->tokenAtual.tipo == TOKEN_WHILE ||
           p->tokenAtual.tipo == TOKEN_REPEAT ||
           p->tokenAtual.tipo == TOKEN_IF ||
           p->tokenAtual.tipo == TOKEN_WRITE) {
        comando(p);
    }
}

static void comando(Parser* p) {
    if (p->tokenAtual.tipo == TOKEN_BEGIN) {
        bloco(p);
        consumir(p, TOKEN_PONTO_VIRGULA);
    } else if (p->tokenAtual.tipo == TOKEN_IDENTIFICADOR) {
        atribuicao(p);
    } else if (p->tokenAtual.tipo == TOKEN_WHILE || p->tokenAtual.tipo == TOKEN_REPEAT) {
        iteracao(p);
    } else if (p->tokenAtual.tipo == TOKEN_IF) {
        decisao(p);
    } else if (p->tokenAtual.tipo == TOKEN_WRITE) {
        escrita(p);
    } else {
        erroSintaxe(p);
    }
}

// Atribuicao: variavel := expressao;  (tipos devem ser iguais)
static void atribuicao(Parser* p) {
    char nome[MAX_NOME];
    int linha = p->linha;
    snprintf(nome, MAX_NOME, "%s", p->tokenAtual.texto);

    consumir(p, TOKEN_IDENTIFICADOR);
    consumir(p, TOKEN_ATRIBUICAO);
    TipoSemantico tipoExpr = expressao(p);
    checarAtribuicao(nome, tipoExpr, linha);
    consumir(p, TOKEN_PONTO_VIRGULA);
}

// while/repeat: a condicao deve ser booleana
static void iteracao(Parser* p) {
    if (p->tokenAtual.tipo == TOKEN_WHILE) {
        consumir(p, TOKEN_WHILE);
        int linha = p->linha;
        TipoSemantico cond = expressao(p);
        checarCondicao(cond, "while", linha);
        consumir(p, TOKEN_DO);
        comando(p);
    } else if (p->tokenAtual.tipo == TOKEN_REPEAT) {
        consumir(p, TOKEN_REPEAT);
        while (p->tokenAtual.tipo != TOKEN_UNTIL && p->tokenAtual.tipo != TOKEN_EOF) {
            comando(p);
        }
        consumir(p, TOKEN_UNTIL);
        int linha = p->linha;
        TipoSemantico cond = expressao(p);
        checarCondicao(cond, "repeat-until", linha);
        consumir(p, TOKEN_PONTO_VIRGULA);
    }
}

// if: a condicao deve ser booleana
static void decisao(Parser* p) {
    consumir(p, TOKEN_IF);
    int linha = p->linha;
    TipoSemantico cond = expressao(p);
    checarCondicao(cond, "if", linha);
    consumir(p, TOKEN_THEN);
    comando(p);
    if (p->tokenAtual.tipo == TOKEN_ELSE) {
        consumir(p, TOKEN_ELSE);
        comando(p);
    }
}

static void escrita(Parser* p) {
    consumir(p, TOKEN_WRITE);
    consumir(p, TOKEN_ABRE_PAR);
    expressao(p);
    consumir(p, TOKEN_FECHA_PAR);
    consumir(p, TOKEN_PONTO_VIRGULA);
}


// ---------------- Expressoes: cada funcao devolve o TIPO da expressao ----------------

static TipoSemantico expressao(Parser* p) {
    return exprLogica(p);
}

static TipoSemantico exprLogica(Parser* p) {
    TipoSemantico esq = exprRelacional(p);
    while (p->tokenAtual.tipo == TOKEN_OR || p->tokenAtual.tipo == TOKEN_AND) {
        OperadorSem op = (p->tokenAtual.tipo == TOKEN_OR) ? OP_OR : OP_AND;
        int linha = p->linha;
        avancar(p);
        TipoSemantico dir = exprRelacional(p);
        esq = tipoBinario(op, esq, dir, linha);
    }
    return esq;
}

static TipoSemantico exprRelacional(Parser* p) {
    TipoSemantico esq = exprAditiva(p);
    while (p->tokenAtual.tipo == TOKEN_IGUAL || p->tokenAtual.tipo == TOKEN_DIFERENTE ||
           p->tokenAtual.tipo == TOKEN_MENOR_IGUAL || p->tokenAtual.tipo == TOKEN_MENOR ||
           p->tokenAtual.tipo == TOKEN_MAIOR_IGUAL || p->tokenAtual.tipo == TOKEN_MAIOR) {
        OperadorSem op;
        switch (p->tokenAtual.tipo) {
            case TOKEN_IGUAL:       op = OP_IGUAL; break;
            case TOKEN_DIFERENTE:   op = OP_DIFERENTE; break;
            case TOKEN_MENOR_IGUAL: op = OP_MENOR_IGUAL; break;
            case TOKEN_MENOR:       op = OP_MENOR; break;
            case TOKEN_MAIOR_IGUAL: op = OP_MAIOR_IGUAL; break;
            default:                op = OP_MAIOR; break;
        }
        int linha = p->linha;
        avancar(p);
        TipoSemantico dir = exprAditiva(p);
        esq = tipoBinario(op, esq, dir, linha);
    }
    return esq;
}

static TipoSemantico exprAditiva(Parser* p) {
    TipoSemantico esq = exprMultiplicativa(p);
    while (p->tokenAtual.tipo == TOKEN_MAIS || p->tokenAtual.tipo == TOKEN_MENOS) {
        OperadorSem op = (p->tokenAtual.tipo == TOKEN_MAIS) ? OP_SOMA : OP_SUB;
        int linha = p->linha;
        avancar(p);
        TipoSemantico dir = exprMultiplicativa(p);
        esq = tipoBinario(op, esq, dir, linha);
    }
    return esq;
}

static TipoSemantico exprMultiplicativa(Parser* p) {
    TipoSemantico esq = exprFator(p);
    while (p->tokenAtual.tipo == TOKEN_MULT || p->tokenAtual.tipo == TOKEN_DIV_REAL ||
           p->tokenAtual.tipo == TOKEN_DIV_INT) {
        OperadorSem op;
        if (p->tokenAtual.tipo == TOKEN_MULT)          op = OP_MULT;
        else if (p->tokenAtual.tipo == TOKEN_DIV_REAL) op = OP_DIV_REAL;
        else                                           op = OP_DIV_INT;
        int linha = p->linha;
        avancar(p);
        TipoSemantico dir = exprFator(p);
        esq = tipoBinario(op, esq, dir, linha);
    }
    return esq;
}

static TipoSemantico exprFator(Parser* p) {
    if (p->tokenAtual.tipo == TOKEN_NOT) {
        int linha = p->linha;
        avancar(p);
        TipoSemantico t = exprFator(p);
        return tipoNot(t, linha);
    } else if (p->tokenAtual.tipo == TOKEN_MENOS) {
        // menos unario (exigido na analise semantica)
        int linha = p->linha;
        avancar(p);
        TipoSemantico t = exprFator(p);
        return tipoMenosUnario(t, linha);
    }
    return exprBasica(p);
}

static TipoSemantico exprBasica(Parser* p) {
    TipoSemantico t = TIPO_ERRO;

    if (p->tokenAtual.tipo == TOKEN_ABRE_PAR) {
        consumir(p, TOKEN_ABRE_PAR);
        t = expressao(p);
        consumir(p, TOKEN_FECHA_PAR);
    } else if (p->tokenAtual.tipo == TOKEN_LITERAL_INTEIRO) {
        t = TIPO_INTEGER;
        avancar(p);
    } else if (p->tokenAtual.tipo == TOKEN_LITERAL_REAL) {
        t = TIPO_REAL;
        avancar(p);
    } else if (p->tokenAtual.tipo == TOKEN_LITERAL_CHAR) {
        t = TIPO_CHARACTER;
        avancar(p);
    } else if (p->tokenAtual.tipo == TOKEN_IDENTIFICADOR) {
        // consulta a tabela ANTES de avancar (o texto do token ainda e o nome)
        t = tipoDaVariavel(p->tokenAtual.texto, p->linha);
        avancar(p);
    } else {
        erroSintaxe(p);
    }
    return t;
}