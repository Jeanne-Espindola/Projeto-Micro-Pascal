#ifndef PARSER_H
#define PARSER_H

#include "Lexer.h"

typedef struct {
    const char* fonte;
    int posicao;
    int linha;
    Token tokenAtual;
} Parser;


void parser_init(Parser* p, const char* codigoFonte);
void parser_analisar(Parser* p);
#endif