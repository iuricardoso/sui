# Exemplos Oficiais Comentados {#examples_guide}

@tableofcontents

O repositório contém dois exemplos completos em `src/samples/` demonstrando tanto a API procedural em C quanto a API orientada a objetos em C++ (veja também o código-fonte completo em @ref basic.c e @ref table.cpp).

---

## 1. Soma de Dois Números em C (`src/samples/basic.c`) {#example_basic}

O arquivo `src/samples/basic.c` implementa uma calculadora simples de soma utilizando exclusivamente `<sui.h>`:

1. **Declaração dos IDs**:
   ```c
   enum {inN1, inN2, btSomar, outResultado};
   ```
   Cada controle recebe um identificador único inteiro.
2. **Função de Callback (`click`)**:
   ```c
   int click(SUI ui) {
       float n1, n2, soma;
       sui_scanf(ui, inN1, "%f", &n1);
       sui_scanf(ui, inN2, "%f", &n2);
       soma = n1 + n2;
       sui_printf(ui, outResultado, "%0.2f", soma);
       return 0;
   }
   ```
   - `sui_scanf()` lê e converte os valores digitados nos campos `inN1` e `inN2`.
   - `sui_printf()` formata o resultado com duas casas decimais e escreve no campo somente leitura `outResultado`.
3. **Montagem e Execução (`main`)**:
   - `sui_new("Soma de dois números")` cria a janela principal.
   - `sui_valueinput()`, `sui_button()`, `sui_setcallback()` e `sui_valueoutput()` constroem a interface verticalmente.
   - `sui_show(ui)` cria os `HWND`s, ajusta a altura da janela e exibe a interface.
   - `sui_run(&ui)` mantém a janela aberta até o usuário fechá-la e libera toda a memória.

---

## 2. Calculadora de Tabela em C++ (`src/samples/table.cpp`) {#example_table}

O arquivo `src/samples/table.cpp` demonstra o uso direto de `<oosui.hpp>`, em especial `oosui::Window`, `oosui::Table`, `oosui::Button`, `oosui::Label` e passagem de contexto via `userData`:

1. **Estrutura de Contexto (`AppContext`)**:
   ```cpp
   struct AppContext {
       Table* pTable;
       Label* pOutCol1;
       Label* pOutCol2;
   };
   ```
   Agrupa ponteiros para os componentes que precisam ser lidos e atualizados pelo callback do botão.
2. **Callback `cbCalc(Component& sender, void* userData)`**:
   - Recupera `AppContext*` a partir de `userData`.
   - Percorre todas as linhas `0..getRowCount()-1` lendo as colunas `0` e `1` com `getCellText(r, col)` e convertendo com `std::stod` dentro de blocos `try/catch`.
   - Atualiza os dois rótulos `pOutCol1` e `pOutCol2` com `setText()`.
3. **Construção Automática em `main()`**:
   - `Window win("Calculadora de Tabela OOSUI")` empilha a janela como painel ativo.
   - `Table table` se registra automaticamente na janela, recebe 2 colunas (`"Coluna 1"`, `"Coluna 2"`) e 10 linhas preenchidas inicialmente com `"5"` e `"15"`.
   - `Button btnCalc("Calcular Soma")`, `Label outCol1(...)` e `Label outCol2(...)` também são registrados automaticamente na `Window` pela ordem de declaração.
   - `btnCalc.setCallback(cbCalc, &ctx)` conecta o evento de clique ao contexto da aplicação.
   - `win.show()` e `win.runEventLoop()` exibem e executam a aplicação.
