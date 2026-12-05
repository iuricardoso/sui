#include "suitable.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace suiTable {

namespace {

std::string trimWhitespace(const std::string& input) {
    size_t start = 0;
    while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
        ++start;
    }
    size_t end = input.size();
    while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
        --end;
    }
    return input.substr(start, end - start);
}

std::string toLowerAscii(std::string value) {
    for (char& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

char detectCsvDelimiter(const std::string& csv) {
    bool inQuotes = false;
    int commaCount = 0;
    int semicolonCount = 0;

    for (size_t i = 0; i < csv.size(); ++i) {
        char ch = csv[i];
        if (ch == '"') {
            if (inQuotes && i + 1 < csv.size() && csv[i + 1] == '"') {
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (!inQuotes) {
            if (ch == '\n' || ch == '\r') break;
            if (ch == ',') ++commaCount;
            if (ch == ';') ++semicolonCount;
        }
    }

    return (semicolonCount > 0 && semicolonCount >= commaCount) ? ';' : ',';
}

std::vector<std::vector<std::string>> parseCsvContent(const std::string& csv, char delimiter) {
    std::vector<std::vector<std::string>> rows;
    if (csv.empty()) return rows;

    char sep = (delimiter == '\0') ? detectCsvDelimiter(csv) : delimiter;

    std::vector<std::string> currentRow;
    std::string currentField;
    bool inQuotes = false;
    bool hasFieldContent = false;

    for (size_t i = 0; i < csv.size(); ++i) {
        char ch = csv[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < csv.size() && csv[i + 1] == '"') {
                    currentField.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                currentField.push_back(ch);
            }
            hasFieldContent = true;
        } else {
            if (ch == '"' && currentField.empty()) {
                inQuotes = true;
                hasFieldContent = true;
            } else if (ch == sep) {
                currentRow.push_back(currentField);
                currentField.clear();
                hasFieldContent = true;
            } else if (ch == '\r' || ch == '\n') {
                if (ch == '\r' && i + 1 < csv.size() && csv[i + 1] == '\n') ++i;
                currentRow.push_back(currentField);
                rows.push_back(currentRow);
                currentRow.clear();
                currentField.clear();
                hasFieldContent = false;
            } else {
                currentField.push_back(ch);
                hasFieldContent = true;
            }
        }
    }

    if (hasFieldContent || !currentRow.empty()) {
        currentRow.push_back(currentField);
        rows.push_back(currentRow);
    }

    return rows;
}

std::string escapeCsvField(const std::string& field, char delimiter) {
    bool needsQuotes = false;
    for (char ch : field) {
        if (ch == delimiter || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) return field;

    std::string out = "\"";
    for (char ch : field) {
        if (ch == '"') out += "\"\"";
        else out.push_back(ch);
    }
    out.push_back('"');
    return out;
}

bool parseStrictInteger(const std::string& text, long long& outValue) {
    std::string trimmed = trimWhitespace(text);
    if (trimmed.empty()) return false;
    try {
        size_t idx = 0;
        outValue = std::stoll(trimmed, &idx, 10);
        return idx == trimmed.size();
    } catch (...) {
        return false;
    }
}

bool parseStrictDecimal(const std::string& text, double& outValue) {
    std::string trimmed = trimWhitespace(text);
    if (trimmed.empty()) return false;
    std::replace(trimmed.begin(), trimmed.end(), ',', '.');
    try {
        size_t idx = 0;
        outValue = std::stod(trimmed, &idx);
        return idx == trimmed.size() && std::isfinite(outValue);
    } catch (...) {
        return false;
    }
}

bool parseStrictBoolean(const std::string& text, bool& outValue) {
    std::string low = toLowerAscii(trimWhitespace(text));
    if (low == "true" || low == "1" || low == "yes" || low == "y") {
        outValue = true;
        return true;
    }
    if (low == "false" || low == "0" || low == "no" || low == "n") {
        outValue = false;
        return true;
    }
    return false;
}

int toListViewFormat(ColumnAlign align) {
    switch (align) {
    case ColumnAlign::Center: return LVCFMT_CENTER;
    case ColumnAlign::Right:  return LVCFMT_RIGHT;
    default:                  return LVCFMT_LEFT;
    }
}

DWORD toEditStyle(ColumnAlign align) {
    switch (align) {
    case ColumnAlign::Center: return ES_CENTER;
    case ColumnAlign::Right:  return ES_RIGHT;
    default:                  return ES_LEFT;
    }
}

std::string defaultColumnTitle(size_t index) {
    return "Column " + std::to_string(index + 1);
}

}

unsigned int TableColumn::nextId() {
    static unsigned int counter = 1;
    return counter++;
}

TableColumn::TableColumn(const std::string& title,
                         int width,
                         ColumnType type,
                         ColumnAlign align,
                         bool readOnly)
    : m_id(nextId()),
      m_title(title),
      m_width(width < 20 ? 20 : width),
      m_type(type),
      m_align(align),
      m_readOnly(readOnly),
      m_decimalPlaces(2),
      m_validator(nullptr) {}

unsigned int TableColumn::getId() const { return m_id; }

const std::string& TableColumn::getTitle() const { return m_title; }

void TableColumn::setTitle(const std::string& title) { m_title = title; }

int TableColumn::getWidth() const { return m_width; }

void TableColumn::setWidth(int width) { m_width = width < 20 ? 20 : width; }

ColumnType TableColumn::getType() const { return m_type; }

void TableColumn::setType(ColumnType type) { m_type = type; }

ColumnAlign TableColumn::getAlign() const { return m_align; }

void TableColumn::setAlign(ColumnAlign align) { m_align = align; }

bool TableColumn::isReadOnly() const { return m_readOnly; }

void TableColumn::setReadOnly(bool readOnly) { m_readOnly = readOnly; }

int TableColumn::getDecimalPlaces() const { return m_decimalPlaces; }

void TableColumn::setDecimalPlaces(int places) {
    if (places < 0) places = 0;
    if (places > 10) places = 10;
    m_decimalPlaces = places;
}

void TableColumn::setValidator(ValidatorFn validator) { m_validator = validator; }

TableColumn::ValidatorFn TableColumn::getValidator() const { return m_validator; }

bool TableColumn::validate(const std::string& value) const {
    std::string trimmed = trimWhitespace(value);
    if (trimmed.empty()) {
        return m_validator ? m_validator(value) : true;
    }

    bool typeOk = true;
    switch (m_type) {
    case ColumnType::Text:
        typeOk = true;
        break;
    case ColumnType::Integer: {
        long long parsed = 0;
        typeOk = parseStrictInteger(trimmed, parsed);
        break;
    }
    case ColumnType::Decimal: {
        double parsed = 0.0;
        typeOk = parseStrictDecimal(trimmed, parsed);
        break;
    }
    case ColumnType::Boolean: {
        bool parsed = false;
        typeOk = parseStrictBoolean(trimmed, parsed);
        break;
    }
    }

    if (!typeOk) return false;
    return m_validator ? m_validator(trimmed) : true;
}

std::string TableColumn::format(const std::string& value) const {
    std::string trimmed = trimWhitespace(value);
    if (trimmed.empty()) return "";

    switch (m_type) {
    case ColumnType::Text:
        return value;
    case ColumnType::Integer: {
        long long parsed = 0;
        return parseStrictInteger(trimmed, parsed) ? std::to_string(parsed) : trimmed;
    }
    case ColumnType::Decimal: {
        double parsed = 0.0;
        if (parseStrictDecimal(trimmed, parsed)) {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(m_decimalPlaces) << parsed;
            return oss.str();
        }
        return trimmed;
    }
    case ColumnType::Boolean: {
        bool parsed = false;
        if (parseStrictBoolean(trimmed, parsed)) {
            return parsed ? "true" : "false";
        }
        return trimmed;
    }
    }
    return value;
}

bool TableColumn::operator==(const TableColumn& other) const {
    return m_id == other.m_id;
}

AbstractTable::AbstractTable(int x, int y, int width, int height)
    : oosui::Component(x, y, width, height) {}

AbstractTable::~AbstractTable() {
    if (m_editor) {
        closeEditor(false, false);
    }
    delete m_view;
    m_view = nullptr;
}

bool AbstractTable::canEditCell(int row, int col) const {
    return !m_readOnly && row >= 0 && row < getLineCount() && col >= 0 && col < getColumnCount();
}

int AbstractTable::getColumnWidth(int col) const {
    (void)col;
    return 100;
}

ColumnAlign AbstractTable::getColumnAlign(int col) const {
    (void)col;
    return ColumnAlign::Left;
}

bool AbstractTable::registerEditResult(int row, int col, EditStatus status) {
    m_lastEditStatus = status;
    m_lastEditRow = row;
    m_lastEditCol = col;
    return status == EditStatus::Confirmed;
}

void AbstractTable::syncCellToView(int row, int col) {
    if (!m_view) return;
    if (row < 0 || row >= getLineCount() || col < 0 || col >= getColumnCount()) return;
    m_view->setCellText(row, col, m_cells[row][col]);
}

void AbstractTable::syncAllToView() {
    if (!m_view) return;

    if (m_editor) {
        closeEditor(false, false);
    }

    while (m_view->getRowCount() > 0) {
        m_view->removeRow(m_view->getRowCount() - 1);
    }
    while (m_view->getColumnCount() > 0) {
        m_view->removeColumn(m_view->getColumnCount() - 1);
    }

    int cols = getColumnCount();
    for (int c = 0; c < cols; ++c) {
        m_view->addColumn(getColumnTitle(c));
    }

    int rows = getLineCount();
    for (int r = 0; r < rows; ++r) {
        m_view->addRow(std::to_string(r + 1));
        for (int c = 0; c < cols; ++c) {
            m_view->setCellText(r, c, m_cells[r][c]);
        }
    }

    HWND grid = m_view->getHWND();
    if (grid) {
        for (int c = 0; c < cols; ++c) {
            ListView_SetColumnWidth(grid, c + 1, getColumnWidth(c));
            LVCOLUMNW column = {};
            column.mask = LVCF_FMT;
            column.fmt = toListViewFormat(getColumnAlign(c));
            SendMessageW(grid, LVM_SETCOLUMNW, c + 1, reinterpret_cast<LPARAM>(&column));
        }
    }

    if (m_selectedLine >= rows) {
        m_selectedLine = -1;
    }
    if (m_selectedLine >= 0) {
        m_view->selectRow(m_selectedLine);
    }
}

bool AbstractTable::getReadOnly() const { return m_readOnly; }

void AbstractTable::setReadOnly(bool readOnly) {
    m_readOnly = readOnly;
    if (m_readOnly && m_editor) {
        closeEditor(false, false);
    }
}

bool AbstractTable::edit(int row, int col) {
    return openEditor(row, col, false);
}

bool AbstractTable::isEditing() const { return m_editor != nullptr; }

EditStatus AbstractTable::getLastEditStatus() const { return m_lastEditStatus; }

int AbstractTable::getLastEditRow() const { return m_lastEditRow; }

int AbstractTable::getLastEditColumn() const { return m_lastEditCol; }

void AbstractTable::setOnEditFinished(EditCallback cb, void* userData) {
    m_onEditFinished = cb;
    m_onEditFinishedData = userData;
}

void AbstractTable::notifyEditFinished(int row, int col, EditStatus status) {
    if (m_onEditFinished) {
        m_onEditFinished(*this, row, col, status, m_onEditFinishedData);
    }
}

bool AbstractTable::openEditor(int row, int col, bool notifyIfBlocked) {
    HWND grid = m_view ? m_view->getHWND() : nullptr;
    if (!grid) return false;

    if (m_editor) {
        closeEditor(true, true);
    }

    if (!canEditCell(row, col)) {
        registerEditResult(row, col, EditStatus::Blocked);
        if (notifyIfBlocked) {
            notifyEditFinished(row, col, EditStatus::Blocked);
        }
        return false;
    }

    ListView_EnsureVisible(grid, row, FALSE);

    RECT cell = {};
    if (!ListView_GetSubItemRect(grid, row, col + 1, LVIR_BOUNDS, &cell)) {
        return false;
    }

    std::wstring text = oosui::utils::to_wstring(m_cells[row][col]);
    m_editor = CreateWindowExW(
        0, L"EDIT", text.c_str(),
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | toEditStyle(getColumnAlign(col)),
        cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top,
        grid, nullptr, GetModuleHandleW(nullptr), nullptr
    );
    if (!m_editor) return false;

    m_editorRow = row;
    m_editorCol = col;

    HFONT font = reinterpret_cast<HFONT>(SendMessageW(grid, WM_GETFONT, 0, 0));
    if (font) {
        SendMessageW(m_editor, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }

    SetWindowSubclass(m_editor, editorProc, 1, reinterpret_cast<DWORD_PTR>(this));
    SetFocus(m_editor);
    SendMessageW(m_editor, EM_SETSEL, 0, -1);
    return true;
}

void AbstractTable::closeEditor(bool commit, bool notify) {
    if (!m_editor || m_closingEditor) return;
    m_closingEditor = true;

    HWND editor = m_editor;
    int row = m_editorRow;
    int col = m_editorCol;

    std::string typed;
    if (commit) {
        int length = GetWindowTextLengthW(editor);
        if (length > 0) {
            std::wstring buffer(length + 1, L'\0');
            GetWindowTextW(editor, &buffer[0], length + 1);
            buffer.resize(length);
            typed = oosui::utils::to_string(buffer);
        }
    }

    bool editorHadFocus = (GetFocus() == editor);

    m_editor = nullptr;
    m_editorRow = -1;
    m_editorCol = -1;
    RemoveWindowSubclass(editor, editorProc, 1);
    DestroyWindow(editor);

    EditStatus result = EditStatus::Cancelled;
    if (commit) {
        edit(row, col, typed);
        result = m_lastEditStatus;
    } else {
        registerEditResult(row, col, EditStatus::Cancelled);
    }

    HWND grid = m_view ? m_view->getHWND() : nullptr;
    if (editorHadFocus && grid) {
        SetFocus(grid);
    }

    m_closingEditor = false;

    if (notify) {
        notifyEditFinished(row, col, result);
    }
}

LRESULT CALLBACK AbstractTable::gridProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refData) {
    (void)id;
    AbstractTable* table = reinterpret_cast<AbstractTable*>(refData);

    switch (msg) {
    case WM_LBUTTONDBLCLK: {
        LVHITTESTINFO hit = {};
        hit.pt.x = static_cast<short>(LOWORD(lParam));
        hit.pt.y = static_cast<short>(HIWORD(lParam));
        ListView_SubItemHitTest(hwnd, &hit);
        if (hit.iItem >= 0 && hit.iSubItem >= 1) {
            table->selectLine(hit.iItem);
            table->openEditor(hit.iItem, hit.iSubItem - 1, true);
            return 0;
        }
        break;
    }
    case WM_KEYDOWN:
        if (wParam == VK_F2 && table->m_selectedLine >= 0 && table->getColumnCount() > 0) {
            table->openEditor(table->m_selectedLine, 0, true);
            return 0;
        }
        [[fallthrough]];
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN: {
        LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
        table->m_selectedLine = ListView_GetNextItem(hwnd, -1, LVNI_SELECTED);
        return result;
    }
    case WM_VSCROLL:
    case WM_HSCROLL:
    case WM_MOUSEWHEEL:
        if (table->m_editor) {
            table->closeEditor(true, true);
        }
        break;
    case WM_DESTROY:
        if (table->m_editor) {
            table->closeEditor(false, false);
        }
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, gridProc, 1);
        break;
    }

    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK AbstractTable::editorProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refData) {
    (void)id;
    AbstractTable* table = reinterpret_cast<AbstractTable*>(refData);

    switch (msg) {
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS | DefSubclassProc(hwnd, msg, wParam, lParam);
    case WM_KEYDOWN:
        if (wParam == VK_RETURN || wParam == VK_TAB) {
            table->closeEditor(true, true);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            table->closeEditor(false, true);
            return 0;
        }
        break;
    case WM_CHAR:
        if (wParam == VK_RETURN || wParam == VK_ESCAPE || wParam == VK_TAB) {
            return 0;
        }
        break;
    case WM_KILLFOCUS:
        table->closeEditor(true, true);
        return 0;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, editorProc, 1);
        break;
    }

    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void AbstractTable::selectLine(int i) {
    if (i < 0 || i >= getLineCount()) {
        m_selectedLine = -1;
        if (m_view && m_view->getHWND()) {
            ListView_SetItemState(m_view->getHWND(), -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        }
        return;
    }
    m_selectedLine = i;
    if (m_view) {
        m_view->selectRow(i);
    }
}

int AbstractTable::getSelectedLine() const { return m_selectedLine; }

void AbstractTable::addLine() {
    insertLine(getLineCount());
}

void AbstractTable::insertLine(int i) {
    if (i < 0) i = 0;
    int currentRows = getLineCount();
    if (i > currentRows) i = currentRows;

    m_cells.insert(m_cells.begin() + i, std::vector<std::string>(getColumnCount(), ""));

    if (m_selectedLine >= i) {
        ++m_selectedLine;
    }

    syncAllToView();
}

void AbstractTable::removeLine(int i) {
    int currentRows = getLineCount();
    if (i < 0 || i >= currentRows) return;

    m_cells.erase(m_cells.begin() + i);

    if (m_selectedLine == i) {
        m_selectedLine = -1;
    } else if (m_selectedLine > i) {
        --m_selectedLine;
    }

    syncAllToView();
}

void AbstractTable::load(const std::string& csv, char delimiter) {
    std::vector<std::vector<std::string>> parsed = parseCsvContent(csv, delimiter);

    size_t maxCols = 0;
    for (const auto& r : parsed) {
        if (r.size() > maxCols) maxCols = r.size();
    }

    m_cells.clear();
    m_selectedLine = -1;

    while (getColumnCount() < static_cast<int>(maxCols)) {
        addColumn();
    }

    int cols = getColumnCount();
    m_cells.assign(parsed.size(), std::vector<std::string>(cols, ""));
    for (size_t r = 0; r < parsed.size(); ++r) {
        for (size_t c = 0; c < parsed[r].size(); ++c) {
            m_cells[r][c] = parsed[r][c];
        }
    }

    syncAllToView();
}

std::string AbstractTable::convertToString(char delimiter, bool includeHeaders) const {
    std::ostringstream oss;
    int cols = getColumnCount();
    int rows = getLineCount();

    if (includeHeaders && cols > 0) {
        for (int c = 0; c < cols; ++c) {
            if (c > 0) oss << delimiter;
            oss << escapeCsvField(getColumnTitle(c), delimiter);
        }
        oss << '\n';
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (c > 0) oss << delimiter;
            oss << escapeCsvField(m_cells[r][c], delimiter);
        }
        if (r + 1 < rows) oss << '\n';
    }

    return oss.str();
}

int AbstractTable::getLineCount() const { return static_cast<int>(m_cells.size()); }

std::string AbstractTable::getCellValue(int row, int col) const {
    if (row < 0 || row >= getLineCount() || col < 0 || col >= getColumnCount()) {
        return "";
    }
    return m_cells[row][col];
}

void AbstractTable::create(HWND parentHwnd, int id) {
    if (!m_view) {
        m_view = new oosui::Table(m_x, m_y, m_width, m_height);
    }
    m_view->create(parentHwnd, id);

    HWND grid = m_view->getHWND();
    if (grid) {
        LONG_PTR style = GetWindowLongPtrW(grid, GWL_STYLE);
        SetWindowLongPtrW(grid, GWL_STYLE, style | LVS_SHOWSELALWAYS | LVS_SINGLESEL | WS_CLIPCHILDREN);
        SetWindowSubclass(grid, gridProc, 1, reinterpret_cast<DWORD_PTR>(this));
    }

    syncAllToView();
}

void AbstractTable::setPosition(int x, int y) {
    m_x = x;
    m_y = y;
    if (m_editor) closeEditor(true, true);
    if (m_view) m_view->setPosition(x, y);
}

void AbstractTable::setSize(int width, int height) {
    m_width = width;
    m_height = height;
    if (m_editor) closeEditor(true, true);
    if (m_view) m_view->setSize(width, height);
}

TextTable::TextTable(int x, int y, int width, int height)
    : AbstractTable(x, y, width, height) {}

void TextTable::addColumn() {
    addColumn(defaultColumnTitle(m_headers.size()));
}

void TextTable::addColumn(const std::string& title) {
    m_headers.push_back(title);
    for (auto& row : m_cells) {
        row.push_back("");
    }
    syncAllToView();
}

void TextTable::insertColumn(int i) {
    if (i < 0) i = 0;
    int cols = static_cast<int>(m_headers.size());
    if (i > cols) i = cols;

    m_headers.insert(m_headers.begin() + i, defaultColumnTitle(m_headers.size()));
    for (auto& row : m_cells) {
        row.insert(row.begin() + i, "");
    }
    syncAllToView();
}

void TextTable::removeColumn(int i) {
    int cols = static_cast<int>(m_headers.size());
    if (i < 0 || i >= cols) return;

    m_headers.erase(m_headers.begin() + i);
    for (auto& row : m_cells) {
        if (i < static_cast<int>(row.size())) {
            row.erase(row.begin() + i);
        }
    }
    syncAllToView();
}

bool TextTable::edit(int row, int col, const std::string& value) {
    if (!canEditCell(row, col)) {
        return registerEditResult(row, col, EditStatus::Blocked);
    }
    m_cells[row][col] = value;
    syncCellToView(row, col);
    return registerEditResult(row, col, EditStatus::Confirmed);
}

int TextTable::getColumnCount() const {
    return static_cast<int>(m_headers.size());
}

std::string TextTable::getColumnTitle(int col) const {
    if (col < 0 || col >= static_cast<int>(m_headers.size())) return "";
    return m_headers[col];
}

std::string TextTable::getTableType() const {
    return "TextTable";
}

ComplexTable::ComplexTable(int x, int y, int width, int height)
    : AbstractTable(x, y, width, height) {}

bool ComplexTable::canEditCell(int row, int col) const {
    if (!AbstractTable::canEditCell(row, col)) return false;
    return !m_columns[col].isReadOnly();
}

int ComplexTable::getColumnWidth(int col) const {
    if (col < 0 || col >= static_cast<int>(m_columns.size())) return AbstractTable::getColumnWidth(col);
    return m_columns[col].getWidth();
}

ColumnAlign ComplexTable::getColumnAlign(int col) const {
    if (col < 0 || col >= static_cast<int>(m_columns.size())) return AbstractTable::getColumnAlign(col);
    return m_columns[col].getAlign();
}

void ComplexTable::addColumn() {
    addColumn(TableColumn(defaultColumnTitle(m_columns.size())));
}

void ComplexTable::addColumn(const TableColumn& col) {
    insertColumn(col, static_cast<int>(m_columns.size()));
}

void ComplexTable::insertColumn(int i) {
    insertColumn(TableColumn(defaultColumnTitle(m_columns.size())), i);
}

void ComplexTable::insertColumn(const TableColumn& col, int index) {
    if (index < 0) index = 0;
    int cols = static_cast<int>(m_columns.size());
    if (index > cols) index = cols;

    m_columns.insert(m_columns.begin() + index, col);
    for (auto& row : m_cells) {
        row.insert(row.begin() + index, "");
    }
    syncAllToView();
}

void ComplexTable::removeColumn(int i) {
    int cols = static_cast<int>(m_columns.size());
    if (i < 0 || i >= cols) return;

    m_columns.erase(m_columns.begin() + i);
    for (auto& row : m_cells) {
        if (i < static_cast<int>(row.size())) {
            row.erase(row.begin() + i);
        }
    }
    syncAllToView();
}

void ComplexTable::removeColumn(const TableColumn& col) {
    for (size_t i = 0; i < m_columns.size(); ++i) {
        if (m_columns[i] == col) {
            removeColumn(static_cast<int>(i));
            return;
        }
    }
    for (size_t i = 0; i < m_columns.size(); ++i) {
        if (m_columns[i].getTitle() == col.getTitle()) {
            removeColumn(static_cast<int>(i));
            return;
        }
    }
}

bool ComplexTable::edit(int row, int col, const std::string& value) {
    if (!canEditCell(row, col)) {
        return registerEditResult(row, col, EditStatus::Blocked);
    }

    const TableColumn& column = m_columns[col];
    if (!column.validate(value)) {
        return registerEditResult(row, col, EditStatus::Invalid);
    }

    m_cells[row][col] = column.format(value);
    syncCellToView(row, col);
    return registerEditResult(row, col, EditStatus::Confirmed);
}

void ComplexTable::load(const std::string& csv, char delimiter) {
    std::vector<std::vector<std::string>> parsed = parseCsvContent(csv, delimiter);

    size_t maxCols = 0;
    for (const auto& r : parsed) {
        if (r.size() > maxCols) maxCols = r.size();
    }

    m_cells.clear();
    m_selectedLine = -1;

    while (m_columns.size() < maxCols) {
        addColumn();
    }

    int cols = static_cast<int>(m_columns.size());
    m_cells.assign(parsed.size(), std::vector<std::string>(cols, ""));

    for (size_t r = 0; r < parsed.size(); ++r) {
        for (size_t c = 0; c < parsed[r].size(); ++c) {
            if (m_columns[c].validate(parsed[r][c])) {
                m_cells[r][c] = m_columns[c].format(parsed[r][c]);
            }
        }
    }

    syncAllToView();
}

int ComplexTable::getColumnCount() const {
    return static_cast<int>(m_columns.size());
}

std::string ComplexTable::getColumnTitle(int col) const {
    if (col < 0 || col >= static_cast<int>(m_columns.size())) return "";
    return m_columns[col].getTitle();
}

std::string ComplexTable::getTableType() const {
    return "ComplexTable";
}

const TableColumn& ComplexTable::getColumn(int col) const {
    return m_columns.at(col);
}

TableColumn& ComplexTable::getColumn(int col) {
    return m_columns.at(col);
}

}
