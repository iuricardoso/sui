/**
 * @file suitable.hpp
 * @brief Extensão orientada a objetos de tabelas (suiTable) para a biblioteca SUI.
 *
 * @details
 * Define o namespace @ref suiTable com a hierarquia de classes solicitada para
 * exibição, edição, validação e serialização CSV de dados tabulares sobre a SUI:
 * - @ref suiTable::TableColumn : metadados, tipo de dado, alinhamento e validação de coluna;
 * - @ref suiTable::AbstractTable : classe base abstrata integrada a `oosui::Component` e `oosui::Table`;
 * - @ref suiTable::TextTable : tabela leve baseada exclusivamente em texto puro (`std::string`);
 * - @ref suiTable::ComplexTable : tabela estruturada com colunas gerenciadas por @ref suiTable::TableColumn.
 */

#ifndef SUITABLE_HPP
#define SUITABLE_HPP

#include "oosui.hpp"
#include <string>
#include <vector>

/**
 * @defgroup suitable_lib Biblioteca suiTable (SUI C++ OO)
 * @brief Hierarquia de tabelas orientadas a objetos sobre a SUI.
 */

/**
 * @brief Namespace da extensão de tabelas orientadas a objetos para a SUI.
 */
namespace suiTable {

/**
 * @ingroup suitable_lib
 * @brief Tipos de dados suportados pelas colunas de uma @ref suiTable::ComplexTable.
 */
enum class ColumnType {
    Text,    ///< Texto livre sem restrição de formato.
    Integer, ///< Número inteiro com sinal opcional.
    Decimal, ///< Número real formatado com casas decimais configuráveis.
    Boolean  ///< Valor lógico (`true`/`false`, `1`/`0`, `sim`/`nao`).
};

/**
 * @ingroup suitable_lib
 * @brief Alinhamento lógico do conteúdo de uma @ref suiTable::TableColumn.
 */
enum class ColumnAlign {
    Left,   ///< Alinhamento à esquerda.
    Center, ///< Alinhamento centralizado.
    Right   ///< Alinhamento à direita.
};

/**
 * @ingroup suitable_lib
 * @brief Representa uma coluna individual configurável dentro de @ref suiTable::ComplexTable.
 *
 * @details
 * Encapsula título do cabeçalho, largura em pixels, tipo de dado, alinhamento,
 * bloqueio individual de leitura, precisão decimal e validador opcional.
 */
class TableColumn {
public:
    /**
     * @brief Assinatura opcional de função para validação personalizada de células.
     * @param value Valor textual candidato.
     * @return `true` se o valor for válido; `false` caso contrário.
     */
    using ValidatorFn = bool(*)(const std::string& value);

private:
    unsigned int m_id;       ///< Identificador único gerado por instância (preservado em cópias).
    std::string m_title;     ///< Título do cabeçalho da coluna.
    int m_width;             ///< Largura configurada em pixels.
    ColumnType m_type;       ///< Tipo de dado aceito pela coluna.
    ColumnAlign m_align;     ///< Alinhamento lógico da coluna.
    bool m_readOnly;         ///< Indica se a coluna individual é somente leitura.
    int m_decimalPlaces;     ///< Casas decimais usadas para `ColumnType::Decimal`.
    ValidatorFn m_validator; ///< Função validadora extra opcional (`nullptr` se não definida).

    /** @brief Gera identificador sequencial único para cada nova instância. @return Novo ID. */
    static unsigned int nextId();

public:
    /**
     * @brief Constrói uma coluna configurável.
     * @param title Título do cabeçalho (padrão `"Coluna"`).
     * @param width Largura em pixels (padrão `120`).
     * @param type Tipo de dado (padrão `ColumnType::Text`).
     * @param align Alinhamento horizontal (padrão `ColumnAlign::Left`).
     * @param readOnly Define se a coluna é somente leitura (padrão `false`).
     */
    explicit TableColumn(const std::string& title = "Coluna",
                         int width = 120,
                         ColumnType type = ColumnType::Text,
                         ColumnAlign align = ColumnAlign::Left,
                         bool readOnly = false);

    /** @brief Retorna o identificador único da coluna. @return ID inteiro positivo. */
    unsigned int getId() const;

    /** @brief Retorna o título do cabeçalho da coluna. @return Título em `std::string`. */
    const std::string& getTitle() const;

    /** @brief Atualiza o título do cabeçalho da coluna. @param title Novo título. */
    void setTitle(const std::string& title);

    /** @brief Retorna a largura configurada em pixels. @return Largura em pixels. */
    int getWidth() const;

    /** @brief Define a largura em pixels (mínimo `20`). @param width Nova largura. */
    void setWidth(int width);

    /** @brief Retorna o tipo de dado da coluna. @return Valor de @ref ColumnType. */
    ColumnType getType() const;

    /** @brief Altera o tipo de dado da coluna. @param type Novo tipo. */
    void setType(ColumnType type);

    /** @brief Retorna o alinhamento da coluna. @return Valor de @ref ColumnAlign. */
    ColumnAlign getAlign() const;

    /** @brief Altera o alinhamento da coluna. @param align Novo alinhamento. */
    void setAlign(ColumnAlign align);

    /** @brief Indica se a coluna individual está bloqueada para edição. @return `true` se somente leitura. */
    bool isReadOnly() const;

    /** @brief Define o estado somente leitura individual da coluna. @param readOnly Estado desejado. */
    void setReadOnly(bool readOnly);

    /** @brief Retorna a quantidade de casas decimais para `ColumnType::Decimal`. @return Casas decimais. */
    int getDecimalPlaces() const;

    /** @brief Define a quantidade de casas decimais (`0..10`) para `ColumnType::Decimal`. @param places Quantidade. */
    void setDecimalPlaces(int places);

    /** @brief Define uma função validadora personalizada opcional. @param validator Ponteiro @ref ValidatorFn. */
    void setValidator(ValidatorFn validator);

    /** @brief Retorna a função validadora personalizada atual. @return Ponteiro @ref ValidatorFn ou `nullptr`. */
    ValidatorFn getValidator() const;

    /**
     * @brief Valida um valor textual segundo o tipo da coluna e o validador personalizado.
     * @param value Texto candidato a gravar na célula.
     * @return `true` se válido; `false` caso contrário.
     */
    bool validate(const std::string& value) const;

    /**
     * @brief Formata um valor válido conforme o tipo da coluna.
     * @param value Texto de entrada.
     * @return Texto formatado.
     */
    std::string format(const std::string& value) const;

    /**
     * @brief Compara duas instâncias de `TableColumn` pelo seu identificador interno.
     * @param other Outra instância de `TableColumn`.
     * @return `true` se representarem a mesma coluna.
     */
    bool operator==(const TableColumn& other) const;
};

/**
 * @ingroup suitable_lib
 * @brief Classe base abstrata de tabela integrada diretamente ao `oosui::Table` da SUI.
 *
 * @details
 * Herda de `oosui::Component` para participar automaticamente do sistema de janelas
 * e layout vertical da SUI (`Window` / `Panel`) e delega toda a renderização visual
 * para um `oosui::Table` interno, sem expor detalhes de baixo nível ao usuário.
 */
class AbstractTable : public oosui::Component {
protected:
    bool m_readOnly = false;                       ///< Estado global de permissão de escrita (`true` = somente leitura).
    int m_selectedLine = -1;                       ///< Índice da linha selecionada (`-1` se nenhuma).
    std::vector<std::vector<std::string>> m_cells; ///< Matriz lógica das células (`linhas` x `colunas`).
    oosui::Table* m_view = nullptr;                ///< Componente `oosui::Table` da SUI responsável pela visualização.

    /**
     * @brief Verifica se uma célula pode ser editada.
     * @param row Índice da linha.
     * @param col Índice da coluna.
     * @return `true` se editável; `false` caso contrário.
     */
    virtual bool canEditCell(int row, int col) const;

    /** @brief Sincroniza uma célula específica com o `oosui::Table` interno. @param row Linha. @param col Coluna. */
    void syncCellToView(int row, int col);

    /** @brief Reconstrói cabeçalhos, linhas e células no `oosui::Table` interno. */
    void syncAllToView();

public:
    /**
     * @brief Constrói a tabela base e a registra automaticamente na janela/painel SUI ativo.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `300`).
     * @param height Altura em pixels (padrão `120`).
     */
    AbstractTable(int x = 0, int y = 0, int width = 300, int height = 120);

    /**
     * @brief Destrutor virtual; libera o `oosui::Table` interno quando criado.
     */
    virtual ~AbstractTable();

    /** @name Controle de Estado e Edição
     * @{
     */

    /** @brief Retorna `true` se a tabela estiver bloqueada apenas para leitura. @return Estado `readOnly`. */
    bool getReadOnly() const;

    /** @brief Bloqueia (`true`) ou libera (`false`) a edição de células da tabela. @param readOnly Novo estado. */
    void setReadOnly(bool readOnly);

    /**
     * @brief Abre uma janela simples da própria SUI para editar interativamente a célula `(row, col)`.
     * @param row Índice da linha.
     * @param col Índice da coluna.
     * @return `true` se a edição foi confirmada e aplicada; `false` se bloqueada, cancelada ou inválida.
     */
    virtual bool edit(int row, int col);

    /**
     * @brief Altera programaticamente o valor da célula `(row, col)` usando as regras da subclasse.
     * @param row Índice da linha.
     * @param col Índice da coluna.
     * @param value Novo texto para a célula.
     * @return `true` se aceito e gravado; `false` se bloqueado ou inválido.
     */
    virtual bool edit(int row, int col, const std::string& value) = 0;

    /**
     * @brief Seleciona e destaca visualmente a linha `i` na interface gráfica SUI.
     * @param i Índice da linha (`0..getLineCount()-1`).
     */
    virtual void selectLine(int i);

    /** @brief Retorna o índice da última linha selecionada (`-1` se nenhuma). @return Índice da linha. */
    int getSelectedLine() const;

    /** @} */

    /** @name Manipulação de Linhas
     * @{
     */

    /** @brief Adiciona uma nova linha vazia ao final da tabela. */
    virtual void addLine();

    /** @brief Insere uma nova linha vazia na posição `i`, deslocando as seguintes para baixo. @param i Índice de inserção. */
    virtual void insertLine(int i);

    /** @brief Remove a linha de índice `i` e reorganiza os índices restantes. @param i Índice da linha. */
    virtual void removeLine(int i);

    /** @} */

    /** @name Manipulação Polimórfica de Colunas
     * @{
     */

    /** @brief Adiciona uma nova coluna padrão ao final da tabela. */
    virtual void addColumn() = 0;

    /** @brief Insere uma nova coluna na posição `i`. @param i Índice de inserção. */
    virtual void insertColumn(int i) = 0;

    /** @brief Remove a coluna localizada no índice `i`. @param i Índice da coluna. */
    virtual void removeColumn(int i) = 0;

    /** @} */

    /** @name Serialização e Persistência CSV
     * @{
     */

    /**
     * @brief Faz o parsing de uma string CSV (vírgula ou ponto e vírgula) e preenche a tabela.
     * @param csv Conteúdo CSV.
     * @param delimiter Delimitador explícito ou caractere nulo para detecção automática.
     */
    virtual void load(const std::string& csv, char delimiter = '\0');

    /**
     * @brief Exporta todas as células atuais da tabela como uma string CSV.
     * @param delimiter Separador de campos (vírgula por padrão).
     * @param includeHeaders Se `true`, inclui uma linha inicial com os títulos das colunas.
     * @return Conteúdo formatado em CSV.
     */
    virtual std::string convertToString(char delimiter = ',', bool includeHeaders = false) const;

    /** @} */

    /** @name Consultas e Integração com SUI
     * @{
     */

    /** @brief Retorna a quantidade atual de linhas. @return Número de linhas. */
    int getLineCount() const;

    /** @brief Retorna a quantidade atual de colunas (implementado por subclasse). @return Número de colunas. */
    virtual int getColumnCount() const = 0;

    /** @brief Retorna o conteúdo textual da célula `(row, col)`. @param row Linha. @param col Coluna. @return Texto da célula. */
    std::string getCellValue(int row, int col) const;

    /** @brief Retorna o título da coluna `col` de forma polimórfica. @param col Índice da coluna. @return Título. */
    virtual std::string getColumnTitle(int col) const = 0;

    /** @brief Retorna o nome concreto da implementação (`"TextTable"` ou `"ComplexTable"`). @return Nome do tipo. */
    virtual std::string getTableType() const = 0;

    /** @brief Cria o `oosui::Table` subjacente dentro do painel/janela SUI pai. @param parentHwnd Pai Win32. @param id ID do controle. */
    void create(HWND parentHwnd, int id) override;

    /** @brief Reposiciona o componente e o `oosui::Table` interno. @param x Posição X. @param y Posição Y. */
    void setPosition(int x, int y) override;

    /** @brief Redimensiona o componente e o `oosui::Table` interno. @param width Largura. @param height Altura. */
    void setSize(int width, int height) override;

    /** @} */
};

/**
 * @ingroup suitable_lib
 * @brief Tabela simples e leve baseada exclusivamente em texto puro (`std::string`).
 */
class TextTable : public AbstractTable {
private:
    std::vector<std::string> m_headers; ///< Títulos em texto simples das colunas.

public:
    /**
     * @brief Constrói uma tabela de texto simples com dimensões padrão compatíveis com a SUI.
     * @param x Posição X (padrão `0`).
     * @param y Posição Y (padrão `0`).
     * @param width Largura (padrão `300`).
     * @param height Altura (padrão `120`).
     */
    TextTable(int x = 0, int y = 0, int width = 300, int height = 120);

    /** @brief Destrutor virtual padrão. */
    virtual ~TextTable() = default;

    /** @brief Adiciona uma coluna de texto padrão ao final. */
    void addColumn() override;

    /** @brief Sobrecarga conveniente que adiciona coluna de texto com título explícito. @param title Título da coluna. */
    void addColumn(const std::string& title);

    /** @brief Insere uma coluna de texto simples na posição `i`. @param i Índice de inserção. */
    void insertColumn(int i) override;

    /** @brief Remove a coluna de texto no índice `i`. @param i Índice da coluna. */
    void removeColumn(int i) override;

    using AbstractTable::edit;

    /**
     * @brief Grava qualquer texto livre na célula `(row, col)` se a tabela não estiver bloqueada.
     * @param row Linha.
     * @param col Coluna.
     * @param value Texto livre.
     * @return `true` se atualizado; `false` caso contrário.
     */
    bool edit(int row, int col, const std::string& value) override;

    /** @brief Retorna a quantidade de colunas. @return Número de colunas. */
    int getColumnCount() const override;

    /** @brief Retorna o título da coluna `col`. @param col Índice da coluna. @return Título. */
    std::string getColumnTitle(int col) const override;

    /** @brief Retorna `"TextTable"`. @return Nome do tipo concreto. */
    std::string getTableType() const override;
};

/**
 * @ingroup suitable_lib
 * @brief Tabela avançada cujas colunas são objetos @ref suiTable::TableColumn com metadados e validação.
 */
class ComplexTable : public AbstractTable {
private:
    std::vector<TableColumn> m_columns; ///< Colunas encapsuladas como objetos `TableColumn`.

protected:
    /** @brief Verifica bloqueio global e bloqueio individual de `m_columns[col]`. */
    bool canEditCell(int row, int col) const override;

public:
    /**
     * @brief Constrói uma tabela complexa com dimensões padrão compatíveis com a SUI.
     * @param x Posição X (padrão `0`).
     * @param y Posição Y (padrão `0`).
     * @param width Largura (padrão `300`).
     * @param height Altura (padrão `120`).
     */
    ComplexTable(int x = 0, int y = 0, int width = 300, int height = 120);

    /** @brief Destrutor virtual padrão. */
    virtual ~ComplexTable() = default;

    /** @brief Adiciona uma coluna `TableColumn` padrão ao final da tabela. */
    void addColumn() override;

    /** @brief Sobrecarga específica: anexa um objeto @ref suiTable::TableColumn configurado. @param col Objeto coluna. */
    void addColumn(const TableColumn& col);

    /** @brief Insere uma coluna `TableColumn` padrão na posição `i`. @param i Índice de inserção. */
    void insertColumn(int i) override;

    /** @brief Sobrecarga específica: insere um objeto @ref suiTable::TableColumn na tabela. @param col Objeto coluna. @param index Índice (padrão `0`). */
    void insertColumn(const TableColumn& col, int index = 0);

    /** @brief Remove a coluna localizada no índice `i`. @param i Índice da coluna. */
    void removeColumn(int i) override;

    /** @brief Sobrecarga específica: localiza e remove a coluna correspondente ao objeto @ref suiTable::TableColumn. @param col Referência à coluna. */
    void removeColumn(const TableColumn& col);

    using AbstractTable::edit;

    /**
     * @brief Valida e formata `value` usando o objeto @ref suiTable::TableColumn correspondente antes de gravar.
     * @param row Linha.
     * @param col Coluna.
     * @param value Texto candidato.
     * @return `true` se válido e gravado; `false` caso contrário.
     */
    bool edit(int row, int col, const std::string& value) override;

    /** @brief Carrega CSV garantindo criação de colunas `TableColumn` e formatação dos valores válidos. @param csv Texto CSV. @param delimiter Separador. */
    void load(const std::string& csv, char delimiter = '\0') override;

    /** @brief Retorna a quantidade de colunas. @return Número de colunas. */
    int getColumnCount() const override;

    /** @brief Retorna o título da coluna `col`. @param col Índice da coluna. @return Título. */
    std::string getColumnTitle(int col) const override;

    /** @brief Retorna `"ComplexTable"`. @return Nome do tipo concreto. */
    std::string getTableType() const override;

    /** @brief Acesso constante ao objeto `TableColumn` de índice `col`. @param col Índice. @return Referência constante. */
    const TableColumn& getColumn(int col) const;

    /** @brief Acesso mutável ao objeto `TableColumn` de índice `col`. @param col Índice. @return Referência mutável. */
    TableColumn& getColumn(int col);
};

} // namespace suiTable

#endif // SUITABLE_HPP
