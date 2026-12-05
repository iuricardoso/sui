# sui — Simplex User Interface

Native graphical user interface library for **Windows**, usable from **C** (`sui.h`) and from **object-oriented C++** (`oosui.hpp` and `suitable.hpp`).

## Project structure

- `src/libsui/include/sui.h` & `src/libsui/src/sui.cpp` — procedural C API (`SUI`, `sui_new`, `sui_valueinput`, `sui_valueoutput`, `sui_button`, `sui_scanf`, `sui_printf`, `sui_alert`, `sui_show`, `sui_run`).
- `src/libsui/include/oosui.hpp` & `src/libsui/src/oosui.cpp` — object-oriented C++ core (`namespace oosui`: `Window`, `Panel`, `VerticalLayout`, `Button`, `Label`, `LinkLabel`, `Input`, `Output`, `Table`).
- `src/libsui/include/suitable.hpp` & `src/libsui/src/suitable.cpp` — **suiTable**, object-oriented table components (`namespace suiTable`: `AbstractTable`, `TextTable`, `ComplexTable`, `TableColumn`, `EditStatus`) with in-place editing by double click, read-only mode, line/column operations, typed validation and CSV import/export.
- `src/samples/` — examples in C (`basic.c`) and C++ (`table.cpp`, `suitable_demo.cpp`).
- `src/tests/test_suitable.cpp` — automated tests of suiTable.
- `src/SUI-v0.5.cbp` — **Code::Blocks** project with the targets `Debug`, `Release`, `suiTable-Demo` and `Tests`.

## suiTable authors

- Gabriel Souza da Silva
- Pedro Luis Dos Santos Morello

## Building and running with Code::Blocks

1. Open `src/SUI-v0.5.cbp` in Code::Blocks.
2. Choose a build target:
   - `suiTable-Demo`: runs `src/samples/suitable_demo.cpp` (double click a cell to edit; the buttons act on the selected target table through `AbstractTable&`).
   - `Debug` / `Release`: run `src/samples/table.cpp`.
   - `Tests`: builds and runs `src/tests/test_suitable.cpp`.
3. Press **F9** (*Build and run*).

## Documentation (Doxygen)

Generate the suiTable HTML documentation and UML diagrams (`docs/suitable/html/index.html`) with:

```powershell
doxygen Doxyfile.suitable
```
