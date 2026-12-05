/**
 * @file suitable.hpp
 * @brief Object-oriented table components (suiTable) for the SUI library.
 * @author Gabriel Souza da Silva
 * @author Pedro Luis Dos Santos Morello
 *
 * @details
 * Declares the @ref suiTable namespace, a modular hierarchy of table components
 * built on top of the SUI library (`oosui.hpp`):
 * - @ref suiTable::TableColumn : column metadata (title, width, alignment, data type and validation);
 * - @ref suiTable::AbstractTable : abstract base class integrated with `oosui::Component` and `oosui::Table`;
 * - @ref suiTable::TextTable : lightweight table that stores plain text only;
 * - @ref suiTable::ComplexTable : structured table whose columns are @ref suiTable::TableColumn objects.
 *
 * Cells are edited in place: a double click on a cell opens an editor inside the cell itself.
 * The library never displays messages; the outcome of every edit is reported through
 * @ref suiTable::EditStatus, so the programmer decides what to show (and in which language).
 */

#ifndef SUITABLE_HPP
#define SUITABLE_HPP

#include "oosui.hpp"
#include <string>
#include <vector>

/**
 * @defgroup suitable_lib suiTable library
 * @brief Object-oriented table hierarchy for the SUI library.
 */

/**
 * @brief Namespace of the object-oriented table components for the SUI library.
 */
namespace suiTable {

/**
 * @ingroup suitable_lib
 * @brief Data types accepted by the columns of a @ref suiTable::ComplexTable.
 */
enum class ColumnType {
    Text,    ///< Free text, no format restriction.
    Integer, ///< Integer number with optional sign.
    Decimal, ///< Real number, formatted with a configurable number of decimal places.
    Boolean  ///< Logical value (`true`/`false`, `1`/`0`, `yes`/`no`).
};

/**
 * @ingroup suitable_lib
 * @brief Horizontal alignment of the content of a column.
 */
enum class ColumnAlign {
    Left,   ///< Left aligned.
    Center, ///< Centered.
    Right   ///< Right aligned.
};

/**
 * @ingroup suitable_lib
 * @brief Outcome of the last edit attempt on a table.
 *
 * @details
 * Returned by @ref suiTable::AbstractTable::getLastEditStatus and passed to the
 * @ref suiTable::AbstractTable::EditCallback, allowing the programmer to react to
 * every edit (show a message, reopen the editor, log, etc.) without the library
 * imposing any text or language.
 */
enum class EditStatus {
    None,      ///< No edit attempt has been made yet.
    Confirmed, ///< The value was accepted and stored in the cell.
    Cancelled, ///< The user cancelled the in-place edit (ESC key); the cell keeps its old value.
    Invalid,   ///< The value is not compatible with the column; the cell keeps its old value.
    Blocked    ///< Editing is not allowed (read-only table, read-only column or non-existent cell).
};

/**
 * @ingroup suitable_lib
 * @brief A configurable column of a @ref suiTable::ComplexTable.
 * @author Gabriel Souza da Silva
 * @author Pedro Luis Dos Santos Morello
 *
 * @details
 * Encapsulates the header title, width in pixels, data type, alignment,
 * per-column read-only flag, decimal precision and an optional custom validator.
 */
class TableColumn {
public:
    /**
     * @brief Signature of an optional custom validation function.
     * @param value Candidate cell value.
     * @return `true` if the value is valid; `false` otherwise.
     */
    using ValidatorFn = bool(*)(const std::string& value);

private:
    unsigned int m_id;       ///< Unique identifier generated per instance (kept by copies).
    std::string m_title;     ///< Header title.
    int m_width;             ///< Width in pixels.
    ColumnType m_type;       ///< Accepted data type.
    ColumnAlign m_align;     ///< Horizontal alignment.
    bool m_readOnly;         ///< Whether this column is read-only.
    int m_decimalPlaces;     ///< Decimal places used by `ColumnType::Decimal`.
    ValidatorFn m_validator; ///< Optional custom validator (`nullptr` when not set).

    /** @brief Generates a sequential unique identifier for each new instance. @return New identifier. */
    static unsigned int nextId();

public:
    /**
     * @brief Creates a configurable column.
     * @param title Header title (default `"Column"`).
     * @param width Width in pixels (default `120`).
     * @param type Data type (default `ColumnType::Text`).
     * @param align Horizontal alignment (default `ColumnAlign::Left`).
     * @param readOnly Whether the column is read-only (default `false`).
     */
    explicit TableColumn(const std::string& title = "Column",
                         int width = 120,
                         ColumnType type = ColumnType::Text,
                         ColumnAlign align = ColumnAlign::Left,
                         bool readOnly = false);

    /** @brief Returns the unique identifier of the column. @return Positive identifier. */
    unsigned int getId() const;

    /** @brief Returns the header title. @return Title. */
    const std::string& getTitle() const;

    /** @brief Changes the header title. @param title New title. */
    void setTitle(const std::string& title);

    /** @brief Returns the width in pixels. @return Width. */
    int getWidth() const;

    /** @brief Changes the width in pixels (minimum `20`). @param width New width. */
    void setWidth(int width);

    /** @brief Returns the data type. @return Data type. */
    ColumnType getType() const;

    /** @brief Changes the data type. @param type New data type. */
    void setType(ColumnType type);

    /** @brief Returns the horizontal alignment. @return Alignment. */
    ColumnAlign getAlign() const;

    /** @brief Changes the horizontal alignment. @param align New alignment. */
    void setAlign(ColumnAlign align);

    /** @brief Tells whether the column is read-only. @return `true` if read-only. */
    bool isReadOnly() const;

    /** @brief Locks (`true`) or unlocks (`false`) editing of this column. @param readOnly New state. */
    void setReadOnly(bool readOnly);

    /** @brief Returns the number of decimal places used by `ColumnType::Decimal`. @return Decimal places. */
    int getDecimalPlaces() const;

    /** @brief Changes the number of decimal places (`0..10`) used by `ColumnType::Decimal`. @param places Decimal places. */
    void setDecimalPlaces(int places);

    /** @brief Sets an optional custom validator. @param validator Validation function, or `nullptr` to remove it. */
    void setValidator(ValidatorFn validator);

    /** @brief Returns the custom validator. @return Validation function or `nullptr`. */
    ValidatorFn getValidator() const;

    /**
     * @brief Checks whether a value is compatible with the column type and the custom validator.
     * @param value Candidate cell value.
     * @return `true` if valid; `false` otherwise.
     */
    bool validate(const std::string& value) const;

    /**
     * @brief Normalizes a valid value according to the column type.
     * @param value Input value.
     * @return Formatted value.
     */
    std::string format(const std::string& value) const;

    /**
     * @brief Compares two columns by their unique identifier.
     * @param other Another column.
     * @return `true` if both represent the same column.
     */
    bool operator==(const TableColumn& other) const;
};

/**
 * @ingroup suitable_lib
 * @brief Abstract base class of the tables, integrated with the SUI `oosui::Table`.
 * @author Gabriel Souza da Silva
 * @author Pedro Luis Dos Santos Morello
 *
 * @details
 * Inherits from `oosui::Component`, so a table declared after an `oosui::Window`
 * is automatically added to it and arranged by the SUI vertical layout. The visual
 * grid is an internal `oosui::Table`.
 *
 * In-place editing:
 * - a double click on a cell (or the F2 key on the selected line) opens an editor inside the cell;
 * - ENTER (or TAB, or clicking elsewhere) confirms the value; ESC cancels it;
 * - when the table is read-only, the double click does not open the editor.
 *
 * Every edit attempt ends with an @ref EditStatus, available through
 * @ref getLastEditStatus and, for in-place edits, also delivered to the callback
 * registered with @ref setOnEditFinished.
 */
class AbstractTable : public oosui::Component {
public:
    /**
     * @brief Callback invoked when an in-place edit finishes.
     * @param table Table whose cell was edited.
     * @param row Line index of the edited cell.
     * @param col Column index of the edited cell.
     * @param status Outcome of the edit (Confirmed, Cancelled, Invalid or Blocked).
     * @param userData Pointer given to @ref setOnEditFinished.
     */
    using EditCallback = void(*)(AbstractTable& table, int row, int col, EditStatus status, void* userData);

protected:
    bool m_readOnly = false;                         ///< Global read-only state.
    int m_selectedLine = -1;                         ///< Selected line index (`-1` when none).
    std::vector<std::vector<std::string>> m_cells;   ///< Cell values (`lines` x `columns`).
    oosui::Table* m_view = nullptr;                  ///< SUI component that displays the grid.
    EditStatus m_lastEditStatus = EditStatus::None;  ///< Outcome of the last edit attempt.
    int m_lastEditRow = -1;                          ///< Line of the last edit attempt.
    int m_lastEditCol = -1;                          ///< Column of the last edit attempt.

    /**
     * @brief Tells whether a cell may be edited.
     * @param row Line index.
     * @param col Column index.
     * @return `true` if editable; `false` otherwise.
     */
    virtual bool canEditCell(int row, int col) const;

    /** @brief Returns the width in pixels used to display a column. @param col Column index. @return Width. */
    virtual int getColumnWidth(int col) const;

    /** @brief Returns the alignment used to display a column. @param col Column index. @return Alignment. */
    virtual ColumnAlign getColumnAlign(int col) const;

    /**
     * @brief Records the outcome of an edit attempt.
     * @param row Line index.
     * @param col Column index.
     * @param status Outcome.
     * @return `true` if `status` is `EditStatus::Confirmed`.
     */
    bool registerEditResult(int row, int col, EditStatus status);

    /** @brief Updates a single cell on screen. @param row Line index. @param col Column index. */
    void syncCellToView(int row, int col);

    /** @brief Rebuilds headers, lines, cells, widths and alignments on screen. */
    void syncAllToView();

private:
    HWND m_editor = nullptr;               ///< In-place editor window (`nullptr` when closed).
    int m_editorRow = -1;                  ///< Line being edited in place.
    int m_editorCol = -1;                  ///< Column being edited in place.
    bool m_closingEditor = false;          ///< Guard against re-entrance while closing the editor.
    EditCallback m_onEditFinished = nullptr; ///< Callback for finished in-place edits.
    void* m_onEditFinishedData = nullptr;  ///< User pointer passed to the callback.

    /**
     * @brief Opens the in-place editor over a cell.
     * @param row Line index.
     * @param col Column index.
     * @param notifyIfBlocked Whether to invoke the callback when editing is not allowed.
     * @return `true` if the editor was opened.
     */
    bool openEditor(int row, int col, bool notifyIfBlocked);

    /**
     * @brief Closes the in-place editor.
     * @param commit `true` to apply the typed value; `false` to discard it (cancel).
     * @param notify Whether to invoke the callback.
     */
    void closeEditor(bool commit, bool notify);

    /** @brief Invokes the edit callback, if any. @param row Line. @param col Column. @param status Outcome. */
    void notifyEditFinished(int row, int col, EditStatus status);

    /** @brief Message handler attached to the grid (double click, selection, scrolling). @param hwnd Grid window. @param msg Message. @param wParam Parameter. @param lParam Parameter. @param id Subclass id. @param refData Table pointer. @return Message result. */
    static LRESULT CALLBACK gridProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refData);

    /** @brief Message handler attached to the in-place editor (ENTER, ESC, TAB, focus loss). @param hwnd Editor window. @param msg Message. @param wParam Parameter. @param lParam Parameter. @param id Subclass id. @param refData Table pointer. @return Message result. */
    static LRESULT CALLBACK editorProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refData);

public:
    /**
     * @brief Creates the table and adds it to the active SUI window or panel.
     * @param x X position in pixels (default `0`).
     * @param y Y position in pixels (default `0`).
     * @param width Width in pixels (default `300`).
     * @param height Height in pixels (default `100`).
     */
    AbstractTable(int x = 0, int y = 0, int width = 300, int height = 100);

    /** @brief Virtual destructor; releases the internal `oosui::Table`. */
    virtual ~AbstractTable();

    /** @name State and editing
     * @{
     */

    /** @brief Tells whether the table is read-only. @return `true` if read-only. */
    bool getReadOnly() const;

    /**
     * @brief Locks (`true`) or unlocks (`false`) the editing of cells.
     * @details While read-only, a double click does not open the editor and every edit ends as `EditStatus::Blocked`.
     * @param readOnly New state.
     */
    void setReadOnly(bool readOnly);

    /**
     * @brief Opens the in-place editor on cell `(row, col)`, exactly as a double click does.
     * @param row Line index.
     * @param col Column index.
     * @return `true` if the editor was opened; `false` if editing is not allowed or the table is not on screen.
     */
    virtual bool edit(int row, int col);

    /**
     * @brief Changes the value of cell `(row, col)` by code, applying the rules of the concrete table.
     * @details Updates @ref getLastEditStatus with `Confirmed`, `Invalid` or `Blocked`. The edit callback is not invoked.
     * @param row Line index.
     * @param col Column index.
     * @param value New value.
     * @return `true` if the value was stored; `false` otherwise.
     */
    virtual bool edit(int row, int col, const std::string& value) = 0;

    /** @brief Tells whether the in-place editor is open. @return `true` while a cell is being edited. */
    bool isEditing() const;

    /** @brief Returns the outcome of the last edit attempt. @return Edit status. */
    EditStatus getLastEditStatus() const;

    /** @brief Returns the line of the last edit attempt (`-1` if none). @return Line index. */
    int getLastEditRow() const;

    /** @brief Returns the column of the last edit attempt (`-1` if none). @return Column index. */
    int getLastEditColumn() const;

    /**
     * @brief Registers the function called whenever an in-place edit finishes.
     * @param cb Callback, or `nullptr` to remove it.
     * @param userData Pointer passed back to the callback.
     */
    void setOnEditFinished(EditCallback cb, void* userData = nullptr);

    /** @brief Selects and highlights line `i`. @param i Line index (`-1` clears the selection). */
    virtual void selectLine(int i);

    /** @brief Returns the selected line (by code or by the user), or `-1`. @return Line index. */
    int getSelectedLine() const;

    /** @} */

    /** @name Lines
     * @{
     */

    /** @brief Appends an empty line at the end of the table. */
    virtual void addLine();

    /** @brief Inserts an empty line at position `i`, moving the following lines down. @param i Insertion index. */
    virtual void insertLine(int i);

    /** @brief Removes line `i`. @param i Line index. */
    virtual void removeLine(int i);

    /** @} */

    /** @name Columns
     * @{
     */

    /** @brief Appends a default column at the right end of the table. */
    virtual void addColumn() = 0;

    /** @brief Inserts a default column at position `i`. @param i Insertion index. */
    virtual void insertColumn(int i) = 0;

    /** @brief Removes column `i`. @param i Column index. */
    virtual void removeColumn(int i) = 0;

    /** @} */

    /** @name CSV serialization
     * @{
     */

    /**
     * @brief Parses CSV text (comma or semicolon separated) and fills the table with it.
     * @param csv CSV content.
     * @param delimiter Field separator, or the null character for automatic detection.
     */
    virtual void load(const std::string& csv, char delimiter = '\0');

    /**
     * @brief Exports all cells as CSV text.
     * @param delimiter Field separator (comma by default).
     * @param includeHeaders If `true`, the first line contains the column titles.
     * @return CSV content.
     */
    virtual std::string convertToString(char delimiter = ',', bool includeHeaders = false) const;

    /** @} */

    /** @name Queries and SUI integration
     * @{
     */

    /** @brief Returns the number of lines. @return Line count. */
    int getLineCount() const;

    /** @brief Returns the number of columns. @return Column count. */
    virtual int getColumnCount() const = 0;

    /** @brief Returns the value of cell `(row, col)` (empty if it does not exist). @param row Line. @param col Column. @return Value. */
    std::string getCellValue(int row, int col) const;

    /** @brief Returns the title of column `col`. @param col Column index. @return Title. */
    virtual std::string getColumnTitle(int col) const = 0;

    /** @brief Returns the name of the concrete class (`"TextTable"` or `"ComplexTable"`). @return Class name. */
    virtual std::string getTableType() const = 0;

    /** @brief Creates the grid inside the parent SUI window or panel. @param parentHwnd Parent window. @param id Control identifier. */
    void create(HWND parentHwnd, int id) override;

    /** @brief Moves the table. @param x X position. @param y Y position. */
    void setPosition(int x, int y) override;

    /** @brief Resizes the table. @param width Width. @param height Height. */
    void setSize(int width, int height) override;

    /** @} */
};

/**
 * @ingroup suitable_lib
 * @brief Lightweight table that stores and displays plain text only.
 * @author Gabriel Souza da Silva
 * @author Pedro Luis Dos Santos Morello
 *
 * @details Any text is accepted in any cell; ideal for logs and simple lists.
 */
class TextTable : public AbstractTable {
private:
    std::vector<std::string> m_headers; ///< Column titles.

public:
    /**
     * @brief Creates an empty text table.
     * @param x X position (default `0`).
     * @param y Y position (default `0`).
     * @param width Width (default `300`).
     * @param height Height (default `100`).
     */
    TextTable(int x = 0, int y = 0, int width = 300, int height = 100);

    /** @brief Virtual destructor. */
    virtual ~TextTable() = default;

    /** @brief Appends a text column titled `"Column N"`. */
    void addColumn() override;

    /** @brief Appends a text column with the given title. @param title Column title. */
    void addColumn(const std::string& title);

    /** @brief Inserts a text column at position `i`. @param i Insertion index. */
    void insertColumn(int i) override;

    /** @brief Removes column `i`. @param i Column index. */
    void removeColumn(int i) override;

    using AbstractTable::edit;

    /**
     * @brief Stores any text in cell `(row, col)` unless editing is blocked.
     * @param row Line index.
     * @param col Column index.
     * @param value Text.
     * @return `true` if stored; `false` if blocked.
     */
    bool edit(int row, int col, const std::string& value) override;

    /** @brief Returns the number of columns. @return Column count. */
    int getColumnCount() const override;

    /** @brief Returns the title of column `col`. @param col Column index. @return Title. */
    std::string getColumnTitle(int col) const override;

    /** @brief Returns `"TextTable"`. @return Class name. */
    std::string getTableType() const override;
};

/**
 * @ingroup suitable_lib
 * @brief Structured table whose columns are @ref suiTable::TableColumn objects.
 * @author Gabriel Souza da Silva
 * @author Pedro Luis Dos Santos Morello
 *
 * @details Each column defines its own width, alignment, data type, read-only flag and
 * validation; invalid values are rejected with `EditStatus::Invalid`.
 */
class ComplexTable : public AbstractTable {
private:
    std::vector<TableColumn> m_columns; ///< Column definitions.

protected:
    /** @brief Checks the global read-only state and the read-only flag of the column. @param row Line. @param col Column. @return `true` if editable. */
    bool canEditCell(int row, int col) const override;

    /** @brief Returns the width defined by the column. @param col Column index. @return Width. */
    int getColumnWidth(int col) const override;

    /** @brief Returns the alignment defined by the column. @param col Column index. @return Alignment. */
    ColumnAlign getColumnAlign(int col) const override;

public:
    /**
     * @brief Creates an empty structured table.
     * @param x X position (default `0`).
     * @param y Y position (default `0`).
     * @param width Width (default `300`).
     * @param height Height (default `100`).
     */
    ComplexTable(int x = 0, int y = 0, int width = 300, int height = 100);

    /** @brief Virtual destructor. */
    virtual ~ComplexTable() = default;

    /** @brief Appends a default text column titled `"Column N"`. */
    void addColumn() override;

    /** @brief Appends a configured column. @param col Column definition. */
    void addColumn(const TableColumn& col);

    /** @brief Inserts a default text column at position `i`. @param i Insertion index. */
    void insertColumn(int i) override;

    /** @brief Inserts a configured column. @param col Column definition. @param index Insertion index (default `0`). */
    void insertColumn(const TableColumn& col, int index = 0);

    /** @brief Removes column `i`. @param i Column index. */
    void removeColumn(int i) override;

    /** @brief Finds and removes the given column. @param col Column to remove. */
    void removeColumn(const TableColumn& col);

    using AbstractTable::edit;

    /**
     * @brief Validates and formats `value` with the column definition before storing it.
     * @param row Line index.
     * @param col Column index.
     * @param value Candidate value.
     * @return `true` if stored; `false` if blocked or invalid.
     */
    bool edit(int row, int col, const std::string& value) override;

    /** @brief Loads CSV text, creating default columns when needed and keeping only valid values. @param csv CSV content. @param delimiter Field separator. */
    void load(const std::string& csv, char delimiter = '\0') override;

    /** @brief Returns the number of columns. @return Column count. */
    int getColumnCount() const override;

    /** @brief Returns the title of column `col`. @param col Column index. @return Title. */
    std::string getColumnTitle(int col) const override;

    /** @brief Returns `"ComplexTable"`. @return Class name. */
    std::string getTableType() const override;

    /** @brief Read-only access to column `col`. @param col Column index. @return Column definition. */
    const TableColumn& getColumn(int col) const;

    /** @brief Access to column `col`. @param col Column index. @return Column definition. */
    TableColumn& getColumn(int col);
};

} // namespace suiTable

#endif // SUITABLE_HPP
