#include <stdio.h>
#include "Parser.h"
#include "semantico/Semantico.h"

int main(int argc, char** argv) {
    const char* nomeArquivo = (argc > 1) ? argv[1] : "teste.mp";

    FILE* arquivo = fopen(nomeArquivo, "r");
    if (!arquivo) {
        printf("Erro ao abrir o arquivo %s\n", nomeArquivo);
        return 1;
    }

    char buffer[4096];
    int tamanho = fread(buffer, 1, sizeof(buffer) - 1, arquivo);
    buffer[tamanho] = '\0';
    fclose(arquivo);

    Parser parser;
    parser_init(&parser, buffer);
    parser_analisar(&parser);

    return houveErroSemantico() ? 1 : 0;
}