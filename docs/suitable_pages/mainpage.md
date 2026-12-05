# suiTable — Object-Oriented Tables for SUI {#mainpage}

@tableofcontents

**Authors:** Gabriel Souza da Silva and Pedro Luis Dos Santos Morello

## Overview {#suitable_overview}

**suiTable** is a C++ object-oriented extension of the **SUI (Simplex User Interface)** library
(`oosui.hpp`) for displaying, editing, validating and serializing tabular data in lightweight
Windows desktop applications and programming courses.

Files:
- **Declarations:** `src/libsui/include/suitable.hpp`
- **Implementation:** `src/libsui/src/suitable.cpp`
- **Example:** `src/samples/suitable_demo.cpp`
- **Tests:** `src/tests/test_suitable.cpp`

All classes live in the @ref suiTable namespace.

---

## Quick start {#suitable_quickstart}

```cpp
#include <oosui.hpp>
#include <suitable.hpp>
using namespace oosui;
using namespace suiTable;

void onEdit(AbstractTable& table, int row, int col, EditStatus status, void* userData) {
    if (status == EditStatus::Invalid) {
        // The application decides what to do: show a message in any language,
        // reopen the editor with table.edit(row, col), log the error, etc.
    }
}

int main() {
    Window win("Products");

    ComplexTable products;
    products.addColumn(TableColumn("Code", 70, ColumnType::Integer, ColumnAlign::Center));
    products.addColumn(TableColumn("Price", 90, ColumnType::Decimal, ColumnAlign::Right));
    products.load("101,249.9\n102,135");
    products.setOnEditFinished(onEdit);

    win.show();
    win.runEventLoop();
    return 0;
}
```

---

## In-place editing and edit status {#suitable_editing}

- **Double click** on a cell (or **F2** on the selected line) opens an editor inside the cell.
- **ENTER**, **TAB** or clicking elsewhere confirms; **ESC** cancels.
- While the table is **read-only** (`setReadOnly(true)`), the double click does not open the editor.
- `edit(row, col)` opens the same in-place editor by code; `edit(row, col, value)` changes a value by code.

The library **never shows messages**. Every edit attempt ends with one of the @ref suiTable::EditStatus values below.

| Status | Meaning |
|---|---|
| `Confirmed` | The value was accepted and stored. |
| `Cancelled` | The user pressed ESC; the cell keeps its old value. |
| `Invalid` | The value is not compatible with the column; the cell keeps its old value. |
| `Blocked` | Editing is not allowed (read-only table, read-only column or non-existent cell). |

The status is available through `getLastEditStatus()`, `getLastEditRow()` and `getLastEditColumn()`,
and in-place edits also call the function registered with `setOnEditFinished()`.

---

## Object-oriented design {#suitable_oop}

1. **Encapsulation:** @ref suiTable::TableColumn hides the column metadata and validation rules;
   @ref suiTable::AbstractTable hides the cell matrix, the selection, the edit state and the internal `oosui::Table`.
2. **Inheritance:** `oosui::Component` → @ref suiTable::AbstractTable → @ref suiTable::TextTable and @ref suiTable::ComplexTable.
3. **Polymorphism:** the virtual methods `addColumn()`, `insertColumn(int)`, `removeColumn(int)`,
   `edit(int, int, const std::string&)`, `getColumnCount()`, `getColumnTitle(int)` and `getTableType()`
   are implemented differently by each concrete table and are called through `AbstractTable&`
   references. When the user confirms an in-place edit, the base class itself calls the virtual
   `edit(row, col, value)`, so a `TextTable` accepts any text while a `ComplexTable` validates it.

---

## Navigation {#suitable_nav}

- @subpage uml_architecture — UML class diagram.
- @ref suiTable::AbstractTable
- @ref suiTable::TextTable
- @ref suiTable::ComplexTable
- @ref suiTable::TableColumn
- @ref suiTable::EditStatus
- @ref suitable_demo.cpp
