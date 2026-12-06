
#include "csmall.h"

int main(int argc, char **argv){
    if (argc != 2){
        fprintf(stderr, "Uso: %s arquivo.csmall\n", argv[0]);
        return EXIT_FAILURE;
    }

    CodigoFonte codigo;

    if (!abrirCodigoFonte(&codigo, argv[1]))
        return EXIT_FAILURE;

    Parser parser ={0};
    parser.codigo = &codigo;

    int sucesso = analisarPrograma(&parser);

    fecharCodigoFonte(&codigo);

    if (sucesso){
        printf("Compilação concluída com sucesso!\n");
        return EXIT_SUCCESS;
    }

    fprintf(stderr, "A compilação falhou. Verifique os erros apresentados.\n");
    return EXIT_FAILURE;
}
