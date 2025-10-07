# Multithreading Image Grayscale Converter

Conversor de imagens para escala de cinza implementado em C com suporte a processamento paralelo usando POSIX threads.

## 📋 Descrição

Este projeto implementa um filtro de conversão para escala de cinza utilizando multithreading para demonstrar ganhos de desempenho com processamento paralelo. O programa divide a imagem em regiões que são processadas simultaneamente por diferentes threads.

### Fórmula de Conversão
```
Cinza = 0.299×R + 0.587×G + 0.114×B
```

## 🚀 Características

- **Processamento Paralelo**: Suporte a 1, 2, 4, 8 ou 16 threads
- **Alto Desempenho**: Implementação otimizada em C com POSIX threads
- **Divisão em Grid**: Processamento por regiões retangulares da imagem
- **Medição de Tempo**: Medição precisa do tempo de execução
- **Formato JPEG**: Suporte completo para entrada e saída em JPEG

## 📦 Arquivos Essenciais

```
Multithreading-SO-/
├── filtro_cinza.c          # Código fonte principal
├── stb_image.h             # Biblioteca para leitura de imagens
├── stb_image_write.h       # Biblioteca para escrita de imagens
├── Makefile                # Script de compilação
├── README.md               # Este arquivo
└── imagens/                # Imagens de teste
    ├── nature.jpg          # Imagem grande (694KB)
    ├── praia.jpg           # Imagem média (76KB)
    └── python.jpg          # Imagem pequena (10KB)
```

## 🔧 Compilação

```bash
make
```

Ou manualmente:
```bash
gcc -O3 -Wall -pthread filtro_cinza.c -o filtro_cinza -lm
```

## 💻 Uso

### Sintaxe
```bash
./filtro_cinza <imagem_entrada> <imagem_saida> <num_threads>
```

### Exemplos

**Processamento sequencial (1 thread):**
```bash
./filtro_cinza imagens/nature.jpg resultado.jpg 1
```

**Processamento paralelo (8 threads):**
```bash
./filtro_cinza imagens/nature.jpg resultado.jpg 8
```

**Teste com diferentes configurações:**
```bash
for t in 1 2 4 8 16; do
    echo "Testando com $t thread(s)..."
    ./filtro_cinza imagens/nature.jpg resultado.jpg $t
done
```

## 📊 Imagens de Teste

O projeto inclui 3 imagens com diferentes resoluções para análise de desempenho:

| Arquivo | Tamanho | Resolução | Uso |
|---------|---------|-----------|-----|
| `nature.jpg` | 694KB | Alta | Teste de carga pesada |
| `praia.jpg` | 76KB | Média | Teste de carga moderada |
| `python.jpg` | 10KB | Baixa | Teste de carga leve |

## 🏗️ Arquitetura

### Divisão da Imagem (exemplo com 8 threads)

```
┌─────┬─────┬─────┬─────┐
│ T1  │ T2  │ T3  │ T4  │  ← Metade superior
├─────┼─────┼─────┼─────┤
│ T5  │ T6  │ T7  │ T8  │  ← Metade inferior
└─────┴─────┴─────┴─────┘
```

Cada thread processa uma região retangular independente, eliminando a necessidade de sincronização.

### Funcionamento

1. **Carregamento**: Imagem é carregada em memória usando `stb_image.h`
2. **Divisão**: Cálculo das regiões para cada thread (grid de colunas × linhas)
3. **Processamento**: Cada thread aplica a fórmula de conversão em sua região
4. **Sincronização**: Aguarda todas as threads finalizarem (`pthread_join`)
5. **Salvamento**: Imagem resultante é salva usando `stb_image_write.h`

## 📈 Performance

O programa exibe automaticamente:
- Tempo de execução em milissegundos
- Speedup em relação à execução sequencial
- Eficiência do paralelismo

### Exemplo de Saída
```
Tempo de execução: 45.32 ms
Speedup: 7.2x
Eficiência: 90%
```

## 🛠️ Requisitos

- **Compilador**: GCC com suporte a C99
- **Sistema**: Linux/Unix com POSIX threads
- **Bibliotecas**: pthread, math (libm)

## 📝 Notas Técnicas

- **Sem GIL**: Ao contrário do Python, C permite verdadeiro paralelismo
- **Zero Locks**: Não há necessidade de mutexes pois as regiões não se sobrepõem
- **Otimização**: Compilado com `-O3` para máximo desempenho
- **Precisão**: Medição de tempo usando `clock_gettime()`

## 🎓 Contexto Acadêmico

Projeto desenvolvido para a disciplina de Sistemas Operacionais da UFLA, demonstrando:
- Programação concorrente com threads
- Análise de desempenho paralelo
- Otimização de algoritmos computacionalmente intensivos

## 📄 Licença

Projeto acadêmico - UFLA

## 👤 Autor

Caetano Vizel
