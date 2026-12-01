#include <suitable.hpp>
#include <cassert>
#include <iostream>

using namespace suiTable;

static bool positiveValidator(const std::string& val) {
    if (val.empty()) return true;
    try {
        return std::stod(val) > 0.0;
    } catch (...) {
        return false;
    }
}

static bool testPolyEdit(AbstractTable& ref, int row, int col, const std::string& val) {
    return ref.edit(row, col, val);
}

static void testPolyColumnOps(AbstractTable& ref) {
    int before = ref.getColumnCount();
    ref.addColumn();
    assert(ref.getColumnCount() == before + 1);
    ref.insertColumn(0);
    assert(ref.getColumnCount() == before + 2);
    ref.removeColumn(0);
    assert(ref.getColumnCount() == before + 1);
    ref.removeColumn(ref.getColumnCount() - 1);
    assert(ref.getColumnCount() == before);
}

int main() {
    TextTable tt;
    assert(tt.getTableType() == "TextTable");
    assert(tt.getReadOnly() == false);
    tt.addColumn();
    tt.addColumn("Obs");
    tt.addLine();
    tt.insertLine(0);
    assert(tt.getLineCount() == 2);
    assert(tt.getColumnCount() == 2);
    assert(testPolyEdit(tt, 0, 0, "abc,123") == true);
    assert(testPolyEdit(tt, 1, 1, "texto \"aspas\"") == true);
    tt.selectLine(1);
    assert(tt.getSelectedLine() == 1);
    testPolyColumnOps(tt);

    std::string csvOut = tt.convertToString();
    TextTable tt2;
    tt2.load(csvOut);
    assert(tt2.getLineCount() == 2);
    assert(tt2.getCellValue(0, 0) == "abc,123");
    assert(tt2.getCellValue(1, 1) == "texto \"aspas\"");

    tt.setReadOnly(true);
    assert(tt.getReadOnly() == true);
    assert(testPolyEdit(tt, 0, 0, "blocked") == false);
    tt.removeLine(0);
    assert(tt.getLineCount() == 1);

    ComplexTable ct;
    assert(ct.getTableType() == "ComplexTable");
    TableColumn cId("ID", 60, ColumnType::Integer, ColumnAlign::Center);
    TableColumn cPrice("Preco", 100, ColumnType::Decimal, ColumnAlign::Right);
    cPrice.setValidator(positiveValidator);
    TableColumn cActive("Ativo", 80, ColumnType::Boolean, ColumnAlign::Center);
    TableColumn cLocked("Fixo", 90, ColumnType::Text, ColumnAlign::Left, true);

    ct.addColumn(cId);
    ct.addColumn(cPrice);
    ct.insertColumn(cActive, 1);
    ct.addColumn(cLocked);
    assert(ct.getColumnCount() == 4);
    assert(ct.getColumnTitle(1) == "Ativo");

    ct.addLine();
    assert(testPolyEdit(ct, 0, 0, "42") == true);
    assert(testPolyEdit(ct, 0, 0, "42.5") == false);
    assert(testPolyEdit(ct, 0, 1, "sim") == true);
    assert(ct.getCellValue(0, 1) == "true");
    assert(testPolyEdit(ct, 0, 2, "19.5") == true);
    assert(ct.getCellValue(0, 2) == "19.50");
    assert(testPolyEdit(ct, 0, 2, "-5") == false);
    assert(testPolyEdit(ct, 0, 3, "nao pode") == false);

    testPolyColumnOps(ct);
    ct.removeColumn(cLocked);
    assert(ct.getColumnCount() == 3);

    ct.load("7;nao;12,5\n8;true;99.1");
    assert(ct.getLineCount() == 2);
    assert(ct.getCellValue(0, 0) == "7");
    assert(ct.getCellValue(0, 1) == "false");
    assert(ct.getCellValue(0, 2) == "12.50");
    assert(ct.getCellValue(1, 2) == "99.10");

    std::cout << "ALL SUITABLE TESTS PASSED!" << std::endl;
    return 0;
}
