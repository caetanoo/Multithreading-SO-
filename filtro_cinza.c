/**
 * ============================================================================
 * FILTRO DE ESCALA DE CINZA COM MULTITHREADING
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>

// Define a implementação das bibliotecas STB (single-header libraries)
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// ============================================================================
// ESTRUTURAS DE DADOS
// ============================================================================

/**
 * Estrutura que representa uma região retangular da imagem
 * Cada thread receberá uma instância desta estrutura com suas coordenadas
 */
typedef struct {
    int linha_inicial;    // Linha Y onde a região começa
    int linha_final;      // Linha Y onde a região termina (exclusivo)
    int coluna_inicial;   // Coluna X onde a região começa
    int coluna_final;     // Coluna X onde a região termina (exclusivo)

    unsigned char *imagem_entrada;  // Ponteiro para dados da imagem original (RGB)
    unsigned char *imagem_saida;    // Ponteiro para dados da imagem de saída (Cinza)

    int largura;          // Largura total da imagem
    int altura;           // Altura total da imagem
    int canais;           // Número de canais (3 para RGB)

    int thread_id;        // ID da thread (para debug/logging)
} RegiaoDaThread;

// ============================================================================
// VARIÁVEIS GLOBAIS
// ============================================================================

// Configurações do grid de divisão
// Para 8 threads: 4 colunas × 2 linhas
// Para 16 threads: 4 colunas × 4 linhas
int GRID_COLUNAS = 4;  // Número de divisões horizontais
int GRID_LINHAS = 2;   // Número de divisões verticais

// ============================================================================
// FUNÇÕES DE UTILIDADE
// ============================================================================

/**
 * Obtém o tempo atual em milissegundos
 * Usado para medir a performance do processamento
 */
double obter_tempo_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000.0) + (tv.tv_usec / 1000.0);
}

/**
 * Converte um pixel RGB para escala de cinza
 *
 * Fórmula de luminância (ponderada para visão humana):
 * - Verde contribui mais (0.587) pois o olho humano é mais sensível
 * - Vermelho contribui moderadamente (0.299)
 * - Azul contribui menos (0.114)
 *
 * @param r Valor do canal vermelho (0-255)
 * @param g Valor do canal verde (0-255)
 * @param b Valor do canal azul (0-255)
 * @return Valor de cinza calculado (0-255)
 */
unsigned char rgb_para_cinza(unsigned char r, unsigned char g, unsigned char b) {
    // Calcula usando ponto flutuante e arredonda para inteiro
    return (unsigned char)(0.299 * r + 0.587 * g + 0.114 * b);
}

// ============================================================================
// FUNÇÃO EXECUTADA POR CADA THREAD
// ============================================================================

/**
 * Função que cada thread executa para processar sua região da imagem
 *
 * Esta função:
 * 1. Recebe os parâmetros da região a processar
 * 2. Itera por todos os pixels da região
 * 3. Converte cada pixel RGB para escala de cinza
 * 4. Escreve o resultado na imagem de saída
 *
 * IMPORTANTE: Não há race conditions pois cada thread escreve em pixels
 * diferentes (regiões não se sobrepõem)
 *
 * @param arg Ponteiro para estrutura RegiaoDaThread
 * @return NULL (padrão pthread)
 */
void *processar_regiao(void *arg) {
    RegiaoDaThread *regiao = (RegiaoDaThread *)arg;

    printf("[Thread %d] Processando região: linhas [%d, %d), colunas [%d, %d)\n",
           regiao->thread_id,
           regiao->linha_inicial, regiao->linha_final,
           regiao->coluna_inicial, regiao->coluna_final);

    // Itera por todas as linhas da região atribuída a esta thread
    for (int y = regiao->linha_inicial; y < regiao->linha_final; y++) {
        // Itera por todas as colunas da região
        for (int x = regiao->coluna_inicial; x < regiao->coluna_final; x++) {

            // CÁLCULO DO ÍNDICE NO ARRAY UNIDIMENSIONAL:
            // - A imagem é armazenada como array 1D: [R,G,B, R,G,B, ...]
            // - Para pixel (x,y): índice = (y * largura + x) * canais
            // - Exemplo: pixel (10, 5) em imagem 640x480 RGB:
            //   índice = (5 * 640 + 10) * 3 = 9630
            int idx = (y * regiao->largura + x) * regiao->canais;

            // Extrai os valores RGB do pixel atual
            unsigned char r = regiao->imagem_entrada[idx + 0];  // Canal vermelho
            unsigned char g = regiao->imagem_entrada[idx + 1];  // Canal verde
            unsigned char b = regiao->imagem_entrada[idx + 2];  // Canal azul

            // Converte para escala de cinza usando a fórmula de luminância
            unsigned char cinza = rgb_para_cinza(r, g, b);

            // Escreve o valor de cinza nos 3 canais (R=G=B=cinza)
            // Isso mantém o formato RGB mas com cores iguais (resultando em cinza)
            regiao->imagem_saida[idx + 0] = cinza;
            regiao->imagem_saida[idx + 1] = cinza;
            regiao->imagem_saida[idx + 2] = cinza;
        }
    }

    printf("[Thread %d] Região processada com sucesso!\n", regiao->thread_id);
    return NULL;
}

// ============================================================================
// FUNÇÃO DE CÁLCULO DA DIVISÃO EM GRID
// ============================================================================

/**
 * Calcula as coordenadas da região para uma thread específica
 *
 * ESTRATÉGIA DE DIVISÃO EM GRID:
 *
 * Para 8 threads (4 colunas × 2 linhas):
 *
 *   ┌─────┬─────┬─────┬─────┐
 *   │ T0  │ T1  │ T2  │ T3  │  ← Linha 0 do grid
 *   ├─────┼─────┼─────┼─────┤
 *   │ T4  │ T5  │ T6  │ T7  │  ← Linha 1 do grid
 *   └─────┴─────┴─────┴─────┘
 *
 * Para thread i:
 * - Linha do grid = i / GRID_COLUNAS (divisão inteira)
 * - Coluna do grid = i % GRID_COLUNAS (resto da divisão)
 *
 * Exemplo: Thread 5
 * - Linha do grid = 5 / 4 = 1
 * - Coluna do grid = 5 % 4 = 1
 * - Posição: segunda linha, segunda coluna
 *
 * @param thread_id ID da thread (0 a num_threads-1)
 * @param largura Largura da imagem em pixels
 * @param altura Altura da imagem em pixels
 * @param regiao Ponteiro para estrutura que receberá as coordenadas
 */
void calcular_regiao(int thread_id, int largura, int altura, RegiaoDaThread *regiao) {
    // Determina a posição no grid (qual célula do grid)
    int linha_grid = thread_id / GRID_COLUNAS;
    int coluna_grid = thread_id % GRID_COLUNAS;

    // Calcula quantos pixels cada célula do grid deve ter
    // Usa divisão inteira, então pode haver pixels restantes
    int pixels_por_coluna = largura / GRID_COLUNAS;
    int pixels_por_linha = altura / GRID_LINHAS;

    // Calcula pixels restantes (quando a divisão não é exata)
    int resto_colunas = largura % GRID_COLUNAS;
    int resto_linhas = altura % GRID_LINHAS;

    // CÁLCULO DAS COORDENADAS:
    //
    // Distribuímos os pixels restantes nas primeiras células
    // Exemplo: 1920 pixels de largura ÷ 4 colunas = 480 pixels/coluna
    //          Se sobrassem 2 pixels, as 2 primeiras colunas teriam 481 pixels

    // Coluna inicial: soma de todas as larguras das colunas anteriores
    regiao->coluna_inicial = coluna_grid * pixels_por_coluna +
                              (coluna_grid < resto_colunas ? coluna_grid : resto_colunas);

    // Largura desta região (considera pixels extras)
    int largura_regiao = pixels_por_coluna + (coluna_grid < resto_colunas ? 1 : 0);
    regiao->coluna_final = regiao->coluna_inicial + largura_regiao;

    // Linha inicial: soma de todas as alturas das linhas anteriores
    regiao->linha_inicial = linha_grid * pixels_por_linha +
                             (linha_grid < resto_linhas ? linha_grid : resto_linhas);

    // Altura desta região (considera pixels extras)
    int altura_regiao = pixels_por_linha + (linha_grid < resto_linhas ? 1 : 0);
    regiao->linha_final = regiao->linha_inicial + altura_regiao;
}

// ============================================================================
// FUNÇÃO PRINCIPAL DE PROCESSAMENTO MULTITHREAD
// ============================================================================

/**
 * Processa a imagem usando múltiplas threads
 *
 * Fluxo:
 * 1. Aloca memória para a imagem de saída
 * 2. Calcula a divisão do grid baseado no número de threads
 * 3. Cria estruturas de dados para cada thread
 * 4. Lança todas as threads
 * 5. Aguarda todas finalizarem (join)
 * 6. Retorna a imagem processada
 *
 * @param imagem_entrada Dados da imagem RGB original
 * @param largura Largura da imagem
 * @param altura Altura da imagem
 * @param canais Número de canais (3 para RGB)
 * @param num_threads Número de threads a usar
 * @return Ponteiro para dados da imagem em escala de cinza
 */
unsigned char *processar_imagem_multithread(unsigned char *imagem_entrada,
                                            int largura, int altura, int canais,
                                            int num_threads) {

    printf("\n=== Iniciando processamento multithread ===\n");
    printf("Imagem: %dx%d pixels (%d canais)\n", largura, altura, canais);
    printf("Threads: %d\n", num_threads);

    // AJUSTE DO GRID BASEADO NO NÚMERO DE THREADS:
    // - Para manter o grid balanceado, calculamos divisores
    // - Priorizamos mais colunas que linhas para melhor cache locality

    if (num_threads == 1) {
        GRID_COLUNAS = 1;
        GRID_LINHAS = 1;
    } else if (num_threads == 2) {
        GRID_COLUNAS = 2;
        GRID_LINHAS = 1;
    } else if (num_threads == 4) {
        GRID_COLUNAS = 2;
        GRID_LINHAS = 2;
    } else if (num_threads == 8) {
        GRID_COLUNAS = 4;
        GRID_LINHAS = 2;
    } else if (num_threads == 16) {
        GRID_COLUNAS = 4;
        GRID_LINHAS = 4;
    } else {
        // Para outros números, tenta aproximar um grid quadrado
        GRID_COLUNAS = (int)ceil(sqrt(num_threads));
        GRID_LINHAS = (num_threads + GRID_COLUNAS - 1) / GRID_COLUNAS;
    }

    printf("Grid configurado: %d colunas × %d linhas = %d regiões\n",
           GRID_COLUNAS, GRID_LINHAS, GRID_COLUNAS * GRID_LINHAS);

    // Aloca memória para a imagem de saída (mesmo tamanho que a entrada)
    size_t tamanho_imagem = largura * altura * canais;
    unsigned char *imagem_saida = (unsigned char *)malloc(tamanho_imagem);

    if (imagem_saida == NULL) {
        fprintf(stderr, "ERRO: Falha ao alocar memória para imagem de saída\n");
        return NULL;
    }

    // Aloca arrays para threads e suas estruturas de dados
    pthread_t *threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    RegiaoDaThread *regioes = (RegiaoDaThread *)malloc(num_threads * sizeof(RegiaoDaThread));

    if (threads == NULL || regioes == NULL) {
        fprintf(stderr, "ERRO: Falha ao alocar memória para threads\n");
        free(imagem_saida);
        if (threads) free(threads);
        if (regioes) free(regioes);
        return NULL;
    }

    // CRIAÇÃO E INICIALIZAÇÃO DAS THREADS
    printf("\n--- Criando threads ---\n");

    for (int i = 0; i < num_threads; i++) {
        // Preenche a estrutura com os parâmetros da região
        regioes[i].thread_id = i;
        regioes[i].imagem_entrada = imagem_entrada;
        regioes[i].imagem_saida = imagem_saida;
        regioes[i].largura = largura;
        regioes[i].altura = altura;
        regioes[i].canais = canais;

        // Calcula as coordenadas específicas desta região
        calcular_regiao(i, largura, altura, &regioes[i]);

        // Cria a thread (ela começa a executar imediatamente)
        int resultado = pthread_create(&threads[i], NULL, processar_regiao, &regioes[i]);

        if (resultado != 0) {
            fprintf(stderr, "ERRO: Falha ao criar thread %d\n", i);
            // Limpa recursos já alocados
            for (int j = 0; j < i; j++) {
                pthread_join(threads[j], NULL);
            }
            free(threads);
            free(regioes);
            free(imagem_saida);
            return NULL;
        }
    }

    // AGUARDA TODAS AS THREADS FINALIZAREM
    printf("\n--- Aguardando threads finalizarem ---\n");

    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\n=== Processamento concluído ===\n");

    // Libera memória das estruturas auxiliares
    free(threads);
    free(regioes);

    return imagem_saida;
}

// ============================================================================
// FUNÇÃO MAIN
// ============================================================================

/**
 * Função principal do programa
 *
 * Argumentos esperados:
 * ./filtro_cinza <entrada.jpg> <saida.jpg> [--threads N]
 *
 * Exemplos:
 * ./filtro_cinza foto.jpg foto_cinza.jpg --threads 8
 * ./filtro_cinza imagem.png resultado.png
 */
int main(int argc, char *argv[]) {
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║   FILTRO DE ESCALA DE CINZA - VERSÃO MULTITHREAD (C)      ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n\n");

    // VALIDAÇÃO DOS ARGUMENTOS DE LINHA DE COMANDO
    if (argc < 3) {
        fprintf(stderr, "Uso: %s <imagem_entrada> <imagem_saida> [--threads N]\n", argv[0]);
        fprintf(stderr, "\nExemplos:\n");
        fprintf(stderr, "  %s foto.jpg foto_cinza.jpg\n", argv[0]);
        fprintf(stderr, "  %s foto.jpg foto_cinza.jpg --threads 8\n", argv[0]);
        return 1;
    }

    char *caminho_entrada = argv[1];
    char *caminho_saida = argv[2];
    int num_threads = 1;  // Padrão: 1 thread (sequencial)

    // Parse do argumento --threads
    if (argc >= 5 && strcmp(argv[3], "--threads") == 0) {
        num_threads = atoi(argv[4]);
        if (num_threads < 1) {
            fprintf(stderr, "ERRO: Número de threads deve ser >= 1\n");
            return 1;
        }
    }

    printf("Arquivo de entrada: %s\n", caminho_entrada);
    printf("Arquivo de saída: %s\n", caminho_saida);
    printf("Número de threads: %d\n\n", num_threads);

    // CARREGAMENTO DA IMAGEM
    printf("Carregando imagem...\n");

    int largura, altura, canais;
    unsigned char *imagem = stbi_load(caminho_entrada, &largura, &altura, &canais, 3);

    if (imagem == NULL) {
        fprintf(stderr, "ERRO: Não foi possível carregar a imagem '%s'\n", caminho_entrada);
        fprintf(stderr, "Verifique se o arquivo existe e está em um formato suportado (JPG, PNG, BMP, etc.)\n");
        return 1;
    }

    printf("✓ Imagem carregada com sucesso!\n");
    printf("  Dimensões: %dx%d pixels\n", largura, altura);
    printf("  Canais: %d\n", canais);
    printf("  Tamanho total: %.2f MB\n\n",
           (largura * altura * canais) / (1024.0 * 1024.0));

    // PROCESSAMENTO DA IMAGEM (COM MEDIÇÃO DE TEMPO)
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║                    INICIANDO PROCESSAMENTO                 ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");

    double inicio = obter_tempo_ms();

    unsigned char *imagem_cinza = processar_imagem_multithread(
        imagem, largura, altura, canais, num_threads
    );

    double fim = obter_tempo_ms();
    double tempo_ms = fim - inicio;

    if (imagem_cinza == NULL) {
        fprintf(stderr, "ERRO: Falha no processamento da imagem\n");
        stbi_image_free(imagem);
        return 1;
    }

    // SALVAMENTO DA IMAGEM RESULTANTE
    printf("\nSalvando imagem processada...\n");

    int sucesso = 0;

    // Determina o formato baseado na extensão do arquivo de saída
    if (strstr(caminho_saida, ".png") != NULL) {
        sucesso = stbi_write_png(caminho_saida, largura, altura, canais, imagem_cinza, largura * canais);
    } else if (strstr(caminho_saida, ".jpg") != NULL || strstr(caminho_saida, ".jpeg") != NULL) {
        sucesso = stbi_write_jpg(caminho_saida, largura, altura, canais, imagem_cinza, 95);
    } else if (strstr(caminho_saida, ".bmp") != NULL) {
        sucesso = stbi_write_bmp(caminho_saida, largura, altura, canais, imagem_cinza);
    } else {
        // Por padrão, salva como PNG
        sucesso = stbi_write_png(caminho_saida, largura, altura, canais, imagem_cinza, largura * canais);
    }

    if (!sucesso) {
        fprintf(stderr, "ERRO: Falha ao salvar a imagem em '%s'\n", caminho_saida);
        stbi_image_free(imagem);
        free(imagem_cinza);
        return 1;
    }

    // EXIBIÇÃO DOS RESULTADOS
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║                    PROCESSAMENTO CONCLUÍDO                 ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n\n");

    printf("✓ Imagem salva com sucesso em: %s\n\n", caminho_saida);

    printf("┌────────────────────────────────────────────────────────────┐\n");
    printf("│ ESTATÍSTICAS DE PERFORMANCE                                │\n");
    printf("├────────────────────────────────────────────────────────────┤\n");
    printf("│ Tempo de execução: %.2f ms                            │\n", tempo_ms);
    printf("│ Threads utilizadas: %-2d                                    │\n", num_threads);
    printf("│ Pixels processados: %d                                │\n", largura * altura);
    printf("│ Velocidade: %.2f Mpixels/segundo                       │\n",
           (largura * altura) / (tempo_ms * 1000.0));
    printf("└────────────────────────────────────────────────────────────┘\n");

    // LIMPEZA DE MEMÓRIA
    stbi_image_free(imagem);
    free(imagem_cinza);

    return 0;
}
