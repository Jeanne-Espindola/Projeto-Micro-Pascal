// Responsável: Roberto - expressões lógicas, comparações e tipos dos comandos
#include "VerificadorLogico.h"
#include <stdio.h>

// Parte A - Comparacoes (<, <=, >, >=)
// Permitir comparacoes numericas entre operandos do mesmo tipo (integer ou real) -> retorna TIPO_BOOLEAN
TipoSemantico verificarComparacaoRelacional(TipoSemantico esquerdo, TipoSemantico direito) {
    if ((esquerdo == TIPO_INTEGER && direito == TIPO_INTEGER) ||
        (esquerdo == TIPO_REAL && direito == TIPO_REAL)) {
        return TIPO_BOOLEAN;
    }
    return TIPO_ERRO;
}

// Parte A - Comparacoes de igualdade (=, <>)
// Permitir comparacoes entre operandos do mesmo tipo, inclusive character e boolean (alem de integer e real)
TipoSemantico verificarComparacaoIgualdade(TipoSemantico esquerdo, TipoSemantico direito) {
    if (esquerdo == direito && esquerdo != TIPO_ERRO) {
        return TIPO_BOOLEAN;
    }
    return TIPO_ERRO;
}

// Parte A - Operacoes logicas (and, or)
// Garantir que operacoes logicas aceitem apenas boolean e retornem boolean
TipoSemantico verificarOperacaoLogica(TipoSemantico esquerdo, TipoSemantico direito) {
    if (esquerdo == TIPO_BOOLEAN && direito == TIPO_BOOLEAN) {
        return TIPO_BOOLEAN;
    }
    return TIPO_ERRO;
}

// Parte B - Verificacao de tipos dos comandos (Atribuicao)
// O enunciado exige que a variavel tenha o MESMO tipo da expressao
// (nao existe conversao implicita, nem de integer para real).
int verificarAtribuicao(TipoSemantico tipoVariavel, TipoSemantico tipoExpressao) {
    if (tipoVariavel == tipoExpressao && tipoVariavel != TIPO_ERRO) {
        return 1; // Valido
    }
    return 0; // Invalido / Erro
}

// Parte B - Verificacao de condicoes (if, while, repeat-until)
// Garantir que todas essas condicoes sejam estritamente booleanas.
int verificarCondicao(TipoSemantico tipoCondicao) {
    if (tipoCondicao == TIPO_BOOLEAN) {
        return 1; // Valido
    }
    return 0; // Invalido / Erro
}