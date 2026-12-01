# Arquitetura e Diagrama de Classes UML {#uml_architecture}

@tableofcontents

## Diagrama de Classes UML Definitivo {#uml_diagram}

```
                        +--------------------------+
                        |    oosui::Component      |
                        +--------------------------+
                                     ^
                                     | (herança)
                        +--------------------------+          usa           +------------------+
                        | <<abstract>>             | ---------------------> |   oosui::Table   |
                        | suiTable::AbstractTable  |                        +------------------+
                        +--------------------------+
                        | # m_readOnly : bool      |
                        | # m_selectedLine : int   |
                        | # m_cells : string[][]   |
                        | # m_view : oosui::Table* |
                        +--------------------------+
                        | + getReadOnly() : bool   |
                        | + setReadOnly(bool)      |
                        | + edit(r, c) : bool      |
                        | + edit(r, c, val)*: bool |
                        | + selectLine(i)          |
                        | + addLine()              |
                        | + insertLine(i)          |
                        | + removeLine(i)          |
                        | + addColumn()*           |
                        | + insertColumn(i)*       |
                        | + removeColumn(i)*       |
                        | + load(csv)              |
                        | + convertToString()      |
                        +--------------------------+
                           ^                    ^
                           | (herança)          | (herança)
        +------------------------+    +----------------------------------+
        |  suiTable::TextTable   |    |      suiTable::ComplexTable      |
        +------------------------+    +----------------------------------+
        | - m_headers : string[] |    | - m_columns : TableColumn[]      |
        +------------------------+    +----------------------------------+
        | + addColumn()          |    | + addColumn()                    |
        | + addColumn(title)     |    | + addColumn(TableColumn)         |
        | + insertColumn(i)      |    | + insertColumn(i)                |
        | + removeColumn(i)      |    | + insertColumn(TableColumn, idx) |
        | + edit(r, c, val)      |    | + removeColumn(i)                |
        +------------------------+    | + removeColumn(TableColumn)      |
                                      | + edit(r, c, val)                |
                                      | + load(csv)                      |
                                      +----------------------------------+
                                                       | 1
                                                       | gerencia (composição)
                                                       v 0..*
                                      +----------------------------------+
                                      |      suiTable::TableColumn       |
                                      +----------------------------------+
                                      | - m_id : unsigned int            |
                                      | - m_title : string               |
                                      | - m_width : int                  |
                                      | - m_type : ColumnType            |
                                      | - m_align : ColumnAlign          |
                                      | - m_readOnly : bool              |
                                      | - m_decimalPlaces : int          |
                                      | - m_validator : ValidatorFn      |
                                      +----------------------------------+
                                      | + validate(val) : bool           |
                                      | + format(val) : string           |
                                      +----------------------------------+
```

---

## Integração Simples com a SUI {#uml_sui}

- `AbstractTable` herda de `oosui::Component` e utiliza `oosui::Table` internamente: basta declarar `Window win("Título"); TextTable tabela;` para que o componente se registre automaticamente na janela e no `VerticalLayout`.
- A edição interativa `edit(row, col)` abre uma janela simples da própria SUI (`oosui::Window` + `oosui::Input` + `oosui::Button`), validando o novo valor através do método polimórfico `edit(row, col, value)`.
