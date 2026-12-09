# Conversor GLC para Forma Normal de Chomsky (FNC)

Programa desenvolvido em C++ que recebe uma Gramática Livre de Contexto (GLC), realiza sua simplificação, eliminação de produções vazias, produções unitárias e símbolos inúteis, e converte a gramática resultante para a Forma Normal de Chomsky (FNC), preservando a linguagem original.

## Requisitos

- Compilador C++ com suporte ao padrão C++17.
- Ambiente Windows, Linux ou compatível.

## Compilação

Para compilar o programa, execute o seguinte comando no terminal:

```bash
g++ -std=c++17 -O2 NOME_DO_PROGRAMA.cpp -o NOME_DO_EXECUTÁVEL
```

Exemplo:

```bash
g++ -std=c++17 -O2 main.cpp -o main
```

## Execução

O programa recebe dois argumentos obrigatórios:

```bash
./main <arquivo_entrada> <arquivo_saida>
```

Exemplo:

```bash
./main 01_teste.txt 01_saida_teste.txt
```

O arquivo de entrada deve conter a descrição de uma GLC seguindo o formato especificado pelo projeto. O arquivo de saída receberá a gramática equivalente convertida para a Forma Normal de Chomsky.

## Modo Verbose

Para acompanhar as etapas intermediárias da transformação, utilize a opção `--verbose`:

```bash
./main 01_teste.txt 01_saida_teste.txt --verbose
```

Nesse modo, o programa registra as gramáticas intermediárias geradas durante cada etapa da conversão em um arquivo de log.

## Etapas da conversão

O programa realiza as seguintes operações:

1. Eliminação de produções vazias (λ).
2. Eliminação de produções unitárias.
3. Eliminação de símbolos inúteis (improdutivos e inalcançáveis).
4. Conversão da gramática simplificada para a Forma Normal de Chomsky.

## Testes

O projeto acompanha arquivos de teste para verificar o funcionamento das etapas de simplificação e conversão, incluindo casos com produções vazias, produções unitárias, símbolos inúteis e linguagem vazia.
