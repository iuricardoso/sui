# UML Class Diagram {#uml_architecture}

@tableofcontents

**Authors:** Gabriel Souza da Silva and Pedro Luis Dos Santos Morello

## Class diagram {#uml_diagram}

```
                        +------------------------------+
                        |       oosui::Component       |
                        +------------------------------+
                                       ^
                                       | (inheritance)
                        +------------------------------+     uses      +----------------+
                        | <<abstract>>                 | ------------> |  oosui::Table  |
                        | suiTable::AbstractTable      |               +----------------+
                        +------------------------------+
                        | # m_readOnly : bool          |
                        | # m_selectedLine : int       |
                        | # m_cells : string[][]       |
                        | # m_lastEditStatus           |
                        +------------------------------+
                        | + getReadOnly() : bool       |
                        | + setReadOnly(bool)          |
                        | + edit(r, c) : bool          |
                        | + edit(r, c, val)* : bool    |
                        | + isEditing() : bool         |
                        | + getLastEditStatus()        |
                        | + setOnEditFinished(cb)      |
                        | + selectLine(i)              |
                        | + addLine()                  |
                        | + insertLine(i)              |
                        | + removeLine(i)              |
                        | + addColumn()*               |
                        | + insertColumn(i)*           |
                        | + removeColumn(i)*           |
                        | + load(csv)                  |
                        | + convertToString() : string |
                        +------------------------------+
                           ^                       ^
                           | (inheritance)         | (inheritance)
        +--------------------------+    +------------------------------------+
        |   suiTable::TextTable    |    |       suiTable::ComplexTable       |
        +--------------------------+    +------------------------------------+
        | - m_headers : string[]   |    | - m_columns : TableColumn[]        |
        +--------------------------+    +------------------------------------+
        | + addColumn()            |    | + addColumn()                      |
        | + addColumn(title)       |    | + addColumn(TableColumn)           |
        | + insertColumn(i)        |    | + insertColumn(i)                  |
        | + removeColumn(i)        |    | + insertColumn(TableColumn, i)     |
        | + edit(r, c, val)        |    | + removeColumn(i)                  |
        +--------------------------+    | + removeColumn(TableColumn)        |
                                        | + edit(r, c, val)                  |
                                        | + load(csv)                        |
                                        +------------------------------------+
                                                         | 1
                                                         | composition
                                                         v 0..*
                                        +------------------------------------+
                                        |        suiTable::TableColumn       |
                                        +------------------------------------+
                                        | - m_title : string                 |
                                        | - m_width : int                    |
                                        | - m_type : ColumnType              |
                                        | - m_align : ColumnAlign            |
                                        | - m_readOnly : bool                |
                                        | - m_decimalPlaces : int            |
                                        | - m_validator : ValidatorFn        |
                                        +------------------------------------+
                                        | + validate(val) : bool             |
                                        | + format(val) : string             |
                                        +------------------------------------+

  <<enumeration>> EditStatus  : None | Confirmed | Cancelled | Invalid | Blocked
  <<enumeration>> ColumnType  : Text | Integer | Decimal | Boolean
  <<enumeration>> ColumnAlign : Left | Center | Right
```

Methods marked with `*` are pure virtual.

---

## In-place edit flow {#uml_edit_flow}

1. The user double clicks a cell (or the program calls `edit(row, col)`).
2. If the table or the column is read-only, the attempt ends as `Blocked`; otherwise an editor opens inside the cell.
3. ESC ends the attempt as `Cancelled`. ENTER, TAB or focus loss call the virtual `edit(row, col, value)`,
   which ends the attempt as `Confirmed` or `Invalid` according to the concrete table.
4. The registered `EditCallback` receives the table, the cell and the final `EditStatus`.
