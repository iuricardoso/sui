# sui — Simplex User Interface

Biblioteca de interface gráfica nativa para **Windows** voltada para **C** (`sui.h`) e **C++ orientado a objetos** (`oosui.hpp` e `suitable.hpp`).

## Estrutura do Projeto

- `src/libsui/include/sui.h` & `src/libsui/src/sui.cpp` — API procedural em C (`SUI`, `sui_new`, `sui_valueinput`, `sui_valueoutput`, `sui_button`, `sui_scanf`, `sui_printf`, `sui_alert`, `sui_show`, `sui_run`).
- `src/libsui/include/oosui.hpp` & `src/libsui/src/oosui.cpp` — núcleo orientado a objetos em C++ (`namespace oosui`: `Window`, `Panel`, `VerticalLayout`, `Button`, `Label`, `LinkLabel`, `Input`, `Output`, `Table`).
- `src/libsui/include/suitable.hpp` & `src/libsui/src/suitable.cpp` — extensão orientada a objetos para tabelas (`namespace suiTable`: `AbstractTable`, `TextTable`, `ComplexTable`, `TableColumn`) com controle de edição, manipulação de linhas/colunas, validação tipada e serialização/parsing CSV.
- `src/samples/` — exemplos em C (`basic.c`) e C++ (`table.cpp`, `suitable_demo.cpp`).
- `src/tests/test_suitable.cpp` — suíte automatizada de testes da extensão `suiTable`.
- `src/SUI-v0.5.cbp` — projeto do **Code::Blocks** com targets `Debug`, `Release`, `suiTable-Demo` e `Tests`.

## Como Compilar e Executar no Code::Blocks

1. Abra `src/SUI-v0.5.cbp` no Code::Blocks.
2. Selecione o target desejado na barra superior:
   - `suiTable-Demo`: executa o demonstrativo completo `src/samples/suitable_demo.cpp` (herança, polimorfismo por referência `AbstractTable&`, `readOnly`, `insertLine`, `removeLine`, `load`, `convertToString`).
   - `Debug` / `Release`: executa `src/samples/table.cpp`.
   - `Tests`: compila e executa os testes automatizados `src/tests/test_suitable.cpp`.
3. Pressione **`F9`** (*Build and run*).

## Documentação (Doxygen)

Para gerar a documentação HTML e diagramas UML da extensão `suiTable` (`docs/suitable/html/index.html`):

```powershell
doxygen Doxyfile.suitable
```
