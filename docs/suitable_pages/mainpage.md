# Biblioteca suiTable — Tabelas Orientadas a Objetos na SUI {#mainpage}

@tableofcontents

## Visão Geral {#suitable_overview}

A **suiTable** é uma extensão C++ orientada a objetos construída diretamente sobre a **SUI (`oosui.hpp`)**, oferecendo manipulação tabular modular e intuitiva para iniciantes e aplicações desktop Windows.

Seus arquivos estão separados dentro da própria SUI (`src/libsui/`):
- **Protótipos:** `src/libsui/include/suitable.hpp`
- **Implementação:** `src/libsui/src/suitable.cpp`
- **Exemplo:** `src/samples/suitable_demo.cpp`

Todas as classes estão encapsuladas no namespace @ref suiTable.

---

## Pilares de Orientação a Objetos {#suitable_oop}

1. **Encapsulamento:** @ref suiTable::TableColumn encapsula metadados, tipo de dado, alinhamento, bloqueio e validação; @ref suiTable::AbstractTable protege `m_readOnly`, `m_selectedLine`, `m_cells` e o `oosui::Table*` interno.
2. **Herança:** `oosui::Component` → @ref suiTable::AbstractTable → @ref suiTable::TextTable e @ref suiTable::ComplexTable.
3. **Polimorfismo:** Métodos virtuais (`addColumn()`, `insertColumn(int)`, `removeColumn(int)`, `edit(int, int, const std::string&)`, `getColumnCount()`, `getColumnTitle(int)`, `getTableType()`) são implementados de forma distinta por `TextTable` e `ComplexTable` e chamados por meio da referência `AbstractTable&`.

---

## Navegação {#suitable_nav}

- @subpage uml_architecture — Diagrama de classes UML definitivo e fluxo de integração com a SUI.
- @ref suiTable::AbstractTable
- @ref suiTable::TextTable
- @ref suiTable::ComplexTable
- @ref suiTable::TableColumn
- @ref suitable_demo.cpp
