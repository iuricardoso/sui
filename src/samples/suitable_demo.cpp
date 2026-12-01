#include <oosui.hpp>
#include <suitable.hpp>
#include <fstream>
#include <sstream>
#include <string>

using namespace oosui;
using namespace suiTable;

std::string testarEdicaoPolimorfica(AbstractTable& tabela,
                                    int linha,
                                    int coluna,
                                    const std::string& valor) {
    bool ok = tabela.edit(linha, coluna, valor);
    return tabela.getTableType() + ": " +
           (ok ? "aceitou \"" + tabela.getCellValue(linha, coluna) + "\""
               : "rejeitou valor");
}

struct AppContext {
    Window* win;
    TextTable* texto;
    ComplexTable* produtos;
    Input* inValor;
    Output* outStatus;
};

void cbTestarPolimorfismo(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    std::string valor = ctx->inValor->getText();

    std::string r1 = testarEdicaoPolimorfica(*ctx->texto, 0, 1, valor);
    std::string r2 = testarEdicaoPolimorfica(*ctx->produtos, 0, 2, valor);

    ctx->outStatus->setText(r1 + " | " + r2);
}

void cbEditarCelula(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    ctx->produtos->selectLine(0);
    if (ctx->produtos->edit(0, 2)) {
        ctx->outStatus->setText("Novo preço: " + ctx->produtos->getCellValue(0, 2));
    } else if (ctx->produtos->getReadOnly()) {
        ctx->outStatus->setText("Edição bloqueada (tabela em somente leitura).");
    }
}

void cbAlternarReadOnly(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    bool novoEstado = !ctx->produtos->getReadOnly();
    ctx->produtos->setReadOnly(novoEstado);
    ctx->outStatus->setText(
        std::string("ComplexTable readOnly = ") + (novoEstado ? "true (bloqueada)" : "false (editável)")
    );
}

void cbInserirLinha(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    ctx->produtos->insertLine(0);
    ctx->produtos->edit(0, 0, "999");
    ctx->produtos->edit(0, 1, "Item Novo");
    ctx->produtos->edit(0, 2, "49.90");
    ctx->produtos->selectLine(0);
    ctx->outStatus->setText("Linha inserida no índice 0 e selecionada.");
}

void cbRemoverLinha(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    if (ctx->produtos->getLineCount() > 0) {
        ctx->produtos->removeLine(0);
        ctx->outStatus->setText("Linha 0 removida. Restam " + std::to_string(ctx->produtos->getLineCount()) + " linha(s).");
    } else {
        ctx->outStatus->setText("Não há linhas para remover.");
    }
}

void cbExportarCsv(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    std::string csv = ctx->produtos->convertToString();

    std::ofstream arquivo("produtos.csv");
    if (arquivo.is_open()) {
        arquivo << csv;
        arquivo.close();
        ctx->outStatus->setText("Arquivo produtos.csv salvo com sucesso!");
        ShowMessage(ctx->win->getHWND(), "Arquivo produtos.csv salvo!\n\n" + csv, "CSV da ComplexTable");
    } else {
        ctx->outStatus->setText("Erro ao criar o arquivo produtos.csv.");
        ShowMessage(ctx->win->getHWND(), "Não foi possível gravar produtos.csv.", "Erro");
    }
}

void cbCarregarCsv(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    std::ifstream arquivo("produtos.csv");
    if (arquivo.is_open()) {
        std::ostringstream ss;
        ss << arquivo.rdbuf();
        ctx->produtos->load(ss.str());
        ctx->outStatus->setText("Arquivo produtos.csv carregado via load()!");
    } else {
        ctx->outStatus->setText("Salve produtos.csv primeiro usando Exportar CSV.");
    }
}

int main() {
    Window win("SUI + suiTable (POO em C++)");

    TextTable tabelaTexto;
    tabelaTexto.addColumn("Tópico");
    tabelaTexto.addColumn("Descrição");
    tabelaTexto.load("POO,Herança e Polimorfismo\nCSV,Leitura e escrita");

    ComplexTable tabelaProdutos;
    TableColumn colCodigo("Código", 80, ColumnType::Integer, ColumnAlign::Center);
    TableColumn colProduto("Produto", 120, ColumnType::Text, ColumnAlign::Left);
    TableColumn colPreco("Preço", 90, ColumnType::Decimal, ColumnAlign::Right);

    tabelaProdutos.addColumn(colCodigo);
    tabelaProdutos.addColumn(colProduto);
    tabelaProdutos.addColumn(colPreco);
    tabelaProdutos.load("101,Teclado,249.9\n102,Mouse,135");

    Input inValor("Valor para teste polimórfico:", "399.9");
    Button btnPolimorfismo("Testar Polimorfismo (AbstractTable&)");
    Button btnEditar("Editar Preço da Linha 1");
    Button btnReadOnly("Alternar Somente Leitura (readOnly)");
    Button btnInserir("Inserir Linha no Índice 0");
    Button btnRemover("Remover Linha 0");
    Button btnCsv("Exportar CSV (produtos.csv)");
    Button btnCarregar("Recarregar CSV (load)");
    Output outStatus("Resultado:");

    AppContext ctx{&win, &tabelaTexto, &tabelaProdutos, &inValor, &outStatus};
    btnPolimorfismo.setCallback(cbTestarPolimorfismo, &ctx);
    btnEditar.setCallback(cbEditarCelula, &ctx);
    btnReadOnly.setCallback(cbAlternarReadOnly, &ctx);
    btnInserir.setCallback(cbInserirLinha, &ctx);
    btnRemover.setCallback(cbRemoverLinha, &ctx);
    btnCsv.setCallback(cbExportarCsv, &ctx);
    btnCarregar.setCallback(cbCarregarCsv, &ctx);

    win.show();
    win.runEventLoop();
    return 0;
}
