# ============================================================================
# Makefile para Filtro de Escala de Cinza com Multithreading
# ============================================================================
#
# Uso:
#   make            - Compila o programa em modo release (otimizado)
#   make debug      - Compila com símbolos de debug e sem otimizações
#   make clean      - Remove arquivos compilados
#   make run        - Compila e executa com imagem de exemplo
#   make test       - Executa testes com diferentes números de threads
#
# ============================================================================

# Compilador
CC = gcc

# Nome do executável
TARGET = filtro_cinza

# Arquivos fonte
SOURCES = filtro_cinza.c

# Flags de compilação comuns
CFLAGS = -Wall -Wextra -std=c99

# Flags de otimização para versão release
CFLAGS_RELEASE = -O3 -march=native -flto

# Flags para debug
CFLAGS_DEBUG = -g -O0 -DDEBUG

# Bibliotecas necessárias
# -lpthread: POSIX threads
# -lm: biblioteca matemática (para funções como sqrt, ceil, etc.)
LDFLAGS = -lpthread -lm

# ============================================================================
# REGRAS DE COMPILAÇÃO
# ============================================================================

# Regra padrão: compilar em modo release (otimizado)
all: release

# Compilação otimizada para performance
release: CFLAGS += $(CFLAGS_RELEASE)
release: $(TARGET)

# Compilação para debug
debug: CFLAGS += $(CFLAGS_DEBUG)
debug: $(TARGET)

# Regra de compilação do executável
$(TARGET): $(SOURCES) stb_image.h stb_image_write.h
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║              Compilando $(TARGET)                          ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(LDFLAGS)
	@echo ""
	@echo "✓ Compilação concluída com sucesso!"
	@echo "  Executável: ./$(TARGET)"
	@echo ""

# ============================================================================
# REGRAS DE LIMPEZA
# ============================================================================

clean:
	@echo "Removendo arquivos compilados..."
	rm -f $(TARGET)
	rm -f *.o
	rm -f *_cinza.jpg *_cinza.png
	@echo "✓ Limpeza concluída!"

# ============================================================================
# REGRAS DE TESTE E EXECUÇÃO
# ============================================================================

# Executa com imagem de exemplo (você precisa ter uma imagem chamada teste.jpg)
run: release
	@echo ""
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║                  EXECUTANDO TESTE                          ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@if [ -f teste.jpg ]; then \
		./$(TARGET) teste.jpg teste_cinza.jpg --threads 8; \
	else \
		echo "AVISO: Arquivo teste.jpg não encontrado."; \
		echo "Crie uma imagem de teste ou use:"; \
		echo "  ./$(TARGET) sua_imagem.jpg saida.jpg --threads 8"; \
	fi

# Executa benchmark com diferentes números de threads
benchmark: release
	@echo ""
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║              BENCHMARK - TESTE DE PERFORMANCE              ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@if [ ! -f teste.jpg ]; then \
		echo "ERRO: Arquivo teste.jpg não encontrado."; \
		echo "Coloque uma imagem de teste com o nome 'teste.jpg'"; \
		exit 1; \
	fi
	@echo "Testando com 1 thread (sequencial)..."
	@./$(TARGET) teste.jpg resultado_1.jpg --threads 1
	@echo ""
	@echo "Testando com 2 threads..."
	@./$(TARGET) teste.jpg resultado_2.jpg --threads 2
	@echo ""
	@echo "Testando com 4 threads..."
	@./$(TARGET) teste.jpg resultado_4.jpg --threads 4
	@echo ""
	@echo "Testando com 8 threads..."
	@./$(TARGET) teste.jpg resultado_8.jpg --threads 8
	@echo ""
	@echo "Testando com 16 threads..."
	@./$(TARGET) teste.jpg resultado_16.jpg --threads 16
	@echo ""
	@echo "✓ Benchmark concluído! Analise os tempos de execução acima."

# ============================================================================
# VERIFICAÇÃO DE DEPENDÊNCIAS
# ============================================================================

# Verifica se as bibliotecas STB estão presentes
check-deps:
	@echo "Verificando dependências..."
	@if [ ! -f stb_image.h ]; then \
		echo "✗ stb_image.h não encontrado!"; \
		echo "  Baixe de: https://raw.githubusercontent.com/nothings/stb/master/stb_image.h"; \
		exit 1; \
	fi
	@if [ ! -f stb_image_write.h ]; then \
		echo "✗ stb_image_write.h não encontrado!"; \
		echo "  Baixe de: https://raw.githubusercontent.com/nothings/stb/master/stb_image_write.h"; \
		exit 1; \
	fi
	@echo "✓ Todas as dependências estão presentes!"

# ============================================================================
# INFORMAÇÕES
# ============================================================================

help:
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║              MAKEFILE - FILTRO DE CINZA                    ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@echo "Comandos disponíveis:"
	@echo ""
	@echo "  make              - Compila em modo release (otimizado)"
	@echo "  make debug        - Compila em modo debug"
	@echo "  make clean        - Remove arquivos compilados"
	@echo "  make run          - Compila e executa com teste.jpg"
	@echo "  make benchmark    - Executa testes com 1,2,4,8,16 threads"
	@echo "  make check-deps   - Verifica se bibliotecas STB estão presentes"
	@echo "  make help         - Mostra esta mensagem"
	@echo ""
	@echo "Exemplo de uso manual:"
	@echo "  ./filtro_cinza foto.jpg foto_cinza.jpg --threads 8"
	@echo ""

# Marca regras que não geram arquivos
.PHONY: all release debug clean run benchmark check-deps help
