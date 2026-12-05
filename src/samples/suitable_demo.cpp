#include <oosui.hpp>
#include <suitable.hpp>
#include <fstream>
#include <sstream>
#include <string>

using namespace oosui;
using namespace suiTable;

struct AppContext {
    TextTable* tabelaTexto;
    ComplexTable* tabelaProdutos;
    AbstractTable* alvo;
    Button* btnAlvo;
    Input* inValor;
    Output* outStatus;
};

std::string descreverStatus(EditStatus status) {
    switch (status) {
    case EditStatus::Confirmed: return "valor confirmado";
    case EditStatus::Cancelled: return "edição cancelada";
    case EditStatus::Invalid:   return "valor inválido para a coluna";
    case EditStatus::Blocked:   return "edição bloqueada";
    default:                    return "nenhuma edição";
    }
}

std::string gravarValor(AbstractTable& tabela, int linha, int coluna, const std::string& valor) {
    tabela.edit(linha, coluna, valor);
    return tabela.getTableType() + ": " + descreverStatus(tabela.getLastEditStatus());
}

void aoTerminarEdicao(AbstractTable& tabela, int linha, int coluna, EditStatus status, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    ctx->outStatus->setText(tabela.getTableType() + " [linha " + std::to_string(linha + 1) + ", " +
                            tabela.getColumnTitle(coluna) + "]: " + descreverStatus(status));
}

void cbAlternarAlvo(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    if (ctx->alvo == ctx->tabelaTexto) {
        ctx->alvo = ctx->tabelaProdutos;
    } else {
        ctx->alvo = ctx->tabelaTexto;
    }
    ctx->btnAlvo->setLabel("Tabela alvo: " + ctx->alvo->getTableType());
    ctx->outStatus->setText("Botões agora atuam sobre a " + ctx->alvo->getTableType() + ".");
}

void cbInserirLinha(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    int selecionada = tabela.getSelectedLine();
    if (selecionada >= 0) {
        tabela.insertLine(selecionada);
        tabela.selectLine(selecionada);
    } else {
        tabela.addLine();
        tabela.selectLine(tabela.getLineCount() - 1);
    }
    ctx->outStatus->setText(tabela.getTableType() + ": linha inserida.");
}

void cbRemoverLinha(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    int selecionada = tabela.getSelectedLine();
    if (selecionada < 0) {
        ctx->outStatus->setText("Selecione uma linha da " + tabela.getTableType() + ".");
        return;
    }
    tabela.removeLine(selecionada);
    ctx->outStatus->setText(tabela.getTableType() + ": linha " + std::to_string(selecionada + 1) + " removida.");
}

void cbAdicionarColuna(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    tabela.addColumn();
    ctx->outStatus->setText(tabela.getTableType() + ": coluna \"" +
                            tabela.getColumnTitle(tabela.getColumnCount() - 1) + "\" adicionada.");
}

void cbRemoverColuna(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    if (tabela.getColumnCount() == 0) {
        ctx->outStatus->setText(tabela.getTableType() + ": não há colunas.");
        return;
    }
    tabela.removeColumn(tabela.getColumnCount() - 1);
    ctx->outStatus->setText(tabela.getTableType() + ": última coluna removida.");
}

void cbAlternarSomenteLeitura(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    tabela.setReadOnly(!tabela.getReadOnly());
    ctx->outStatus->setText(tabela.getTableType() +
                            (tabela.getReadOnly() ? ": somente leitura (duplo clique bloqueado)."
                                                  : ": edição liberada (duplo clique edita)."));
}

void cbExportarCsv(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    std::string nomeArquivo = tabela.getTableType() + ".csv";
    std::ofstream arquivo(nomeArquivo);
    if (!arquivo.is_open()) {
        ctx->outStatus->setText("Não foi possível gravar " + nomeArquivo + ".");
        return;
    }
    arquivo << tabela.convertToString();
    ctx->outStatus->setText(nomeArquivo + " salvo.");
}

void cbCarregarCsv(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    AbstractTable& tabela = *ctx->alvo;
    std::string nomeArquivo = tabela.getTableType() + ".csv";
    std::ifstream arquivo(nomeArquivo);
    if (!arquivo.is_open()) {
        ctx->outStatus->setText("Exporte " + nomeArquivo + " primeiro.");
        return;
    }
    std::ostringstream conteudo;
    conteudo << arquivo.rdbuf();
    tabela.load(conteudo.str());
    ctx->outStatus->setText(nomeArquivo + " carregado.");
}

void cbTestarPolimorfismo(Component&, void* userData) {
    AppContext* ctx = static_cast<AppContext*>(userData);
    std::string valor = ctx->inValor->getText();
    std::string r1 = gravarValor(*ctx->tabelaTexto, 0, 1, valor);
    std::string r2 = gravarValor(*ctx->tabelaProdutos, 0, 2, valor);
    ctx->outStatus->setText(r1 + " | " + r2);
}

int main() {
    Window win("SUI + suiTable", 80, 20);

    Label dica("Duplo clique numa célula para editar.");

    TextTable tabelaTexto;
    tabelaTexto.addColumn("Tópico");
    tabelaTexto.addColumn("Descrição");
    tabelaTexto.load("POO,Herança e polimorfismo\nCSV,Leitura e escrita");

    ComplexTable tabelaProdutos;
    tabelaProdutos.addColumn(TableColumn("Código", 70, ColumnType::Integer, ColumnAlign::Center));
    tabelaProdutos.addColumn(TableColumn("Produto", 110, ColumnType::Text));
    tabelaProdutos.addColumn(TableColumn("Preço", 90, ColumnType::Decimal, ColumnAlign::Right));
    tabelaProdutos.load("101,Teclado,249.9\n102,Mouse,135");

    Button btnAlvo("Tabela alvo: TextTable", 0, 0, 0, 28);
    Button btnInserirLinha("Inserir linha", 0, 0, 0, 28);
    Button btnRemoverLinha("Remover linha selecionada", 0, 0, 0, 28);
    Button btnAdicionarColuna("Adicionar coluna", 0, 0, 0, 28);
    Button btnRemoverColuna("Remover última coluna", 0, 0, 0, 28);
    Button btnSomenteLeitura("Alternar somente leitura", 0, 0, 0, 28);
    Button btnExportar("Exportar CSV", 0, 0, 0, 28);
    Button btnCarregar("Carregar CSV", 0, 0, 0, 28);

    Input inValor("Valor para o teste polimórfico:", "399.9");
    Button btnPolimorfismo("Gravar valor nas duas tabelas", 0, 0, 0, 28);
    Output outStatus("Resultado:");

    AppContext ctx{&tabelaTexto, &tabelaProdutos, &tabelaTexto, &btnAlvo, &inValor, &outStatus};

    tabelaTexto.setOnEditFinished(aoTerminarEdicao, &ctx);
    tabelaProdutos.setOnEditFinished(aoTerminarEdicao, &ctx);

    btnAlvo.setCallback(cbAlternarAlvo, &ctx);
    btnInserirLinha.setCallback(cbInserirLinha, &ctx);
    btnRemoverLinha.setCallback(cbRemoverLinha, &ctx);
    btnAdicionarColuna.setCallback(cbAdicionarColuna, &ctx);
    btnRemoverColuna.setCallback(cbRemoverColuna, &ctx);
    btnSomenteLeitura.setCallback(cbAlternarSomenteLeitura, &ctx);
    btnExportar.setCallback(cbExportarCsv, &ctx);
    btnCarregar.setCallback(cbCarregarCsv, &ctx);
    btnPolimorfismo.setCallback(cbTestarPolimorfismo, &ctx);

    win.show();
    win.runEventLoop();
    return 0;
}
