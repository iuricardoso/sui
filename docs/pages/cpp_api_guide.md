# Guia Completo da API C++ (OOSUI) {#cpp_api_guide}

@tableofcontents

A camada C++ (**OOSUI** — *Object-Oriented SUI*) é declarada em `oosui.hpp` e implementada em `oosui.cpp` dentro do namespace `oosui`. Ela oferece controle direto sobre janelas, painéis, layouts, tipografia, cores, links e tabelas.

---

## Janela Principal e Painéis (`Window` e `Panel`) {#cpp_window_panel}

### `oosui::Window`

Representa a janela principal da aplicação. Por padrão, é criada nas coordenadas `(100, 100)` com largura `360` e altura `300`. Na criação dos controles (`show()` -> `create()`), a altura da janela é ajustada automaticamente ao conteúdo (`adjustToContent()`).

```cpp
oosui::Window win("Título da Janela");
// ... instancie componentes aqui ...
win.show();
win.runEventLoop();
```

Métodos principais:
- `setTitle(...)`: altera o título da janela (`std::wstring` ou `std::string`).
- `maximize()` / `minimize()`: maximiza (`SW_MAXIMIZE`) ou minimiza (`SW_MINIMIZE`) a janela após criada.
- `show()`: encerra a pilha de construção, cria o `HWND` da janela e dos filhos (se necessário), exibe a janela e foca o primeiro componente navegável.
- `runEventLoop()`: executa o loop de mensagens até `WM_DESTROY`.

### `oosui::Panel`

Contêiner intermediário que permite agrupar componentes com layout, cores e fontes próprias. Ao ser construído, chama `startBuilding()`, tornando-se o painel ativo para os componentes declarados em seguida:

```cpp
Window win("Painel Aninhado");
Panel grupo(0, 0, 340, 100);
grupo.setBgColor(RGB(230, 235, 245));
Label lbl("Dentro do painel");
Button btn("Ação");
grupo.endBuilding(); // Volta o foco de construção para 'win'

Button btnFora("Fora do painel");
win.show();
win.runEventLoop();
```

> **Importante:** Como `Panel::Panel()` empurra o painel na pilha, lembre-se de chamar `endBuilding()` ao terminar de adicionar os filhos desse painel antes de adicionar novos filhos ao painel pai (a menos que o painel interno saia de escopo — o que destruiria os ponteiros se não houver cuidado!).

---

## Layouts (`Layout` e `VerticalLayout`) {#cpp_layouts}

Todo `Panel` (inclusive `Window`) nasce com um `oosui::VerticalLayout` padrão (`spacing = 5`, `margin = 10`, `autoWidth = true`).

### `oosui::VerticalLayout`

Organiza os componentes do painel em coluna única de cima para baixo:
- `setSpacing(int spacing)`: espaço vertical em pixels entre componentes consecutivos (padrão `5`).
- `setMargin(int margin)` / `setMargins(top, bottom, left, right)`: define as margens internas do painel (padrão `10` em todos os lados).
- `setAutoWidth(bool autoWidth)`: quando `true` (padrão), ajusta a largura de cada componente para `panel->getWidth() - marginLeft - marginRight`; quando `false`, preserva `comp->getWidth()`.
- `update(Panel* panel)`: recalcula e aplica posição e tamanho de cada componente filho.

Você pode substituir o layout de um painel com `panel.setLayout(new VerticalLayout(10, 16))` (o painel assume a posse do ponteiro e deleta o layout anterior) ou criar sua própria subclasse de `oosui::Layout` implementando `update(Panel* panel)`.

---

## Estilização: Cores e Fontes {#cpp_styling}

Todos os componentes herdam de `oosui::Component` os seguintes métodos de estilo:

- `setBgColor(COLORREF color, bool explicitOverride = true)`: altera a cor de fundo (ex.: `RGB(240, 240, 240)`).
- `setTextColor(COLORREF color, bool explicitOverride = true)`: altera a cor do texto.
- `setFont(family, size, style = Gdiplus::FontStyleRegular, explicitOverride = true)`: altera família da fonte (padrão `L"Segoe UI"`), tamanho em pontos (padrão `12.0f`) e estilo (`Gdiplus::FontStyleRegular`, `Gdiplus::FontStyleBold`, `Gdiplus::FontStyleItalic`, etc.).

### Regra de Herança e Sobrescrita (`explicitOverride`)

- Quando `setBgColor`, `setTextColor` ou `setFont` são chamados diretamente pelo usuário (`explicitOverride = true`), o componente marca internamente `m_hasCustomBgColor`, `m_hasCustomTextColor` ou `m_hasCustomFont` como `true`.
- Quando chamados em um `Panel`/`Window`, a alteração propaga automaticamente para todos os componentes filhos que **não** possuem customização explícita (`explicitOverride = false`), e novos componentes adicionados depois também herdam os estilos atuais do painel.

---

## Controles Disponíveis {#cpp_controls}

### `oosui::Button`
- Altura padrão: `35` px. Cor de fundo padrão: `RGB(225, 225, 225)`.
- Callback: `setCallback(ClickCallback cb, void* userData)`, onde `ClickCallback` é `void(*)(Component& sender, void* userData)`.
- `setLabel(...)`: atualiza o texto do botão.
- `triggerClick()`: dispara manualmente o callback registrado.
- Renderização: GDI+ com anti-aliasing, cor mais escura ao pressionar (`RGB(180, 180, 180)`) e borda azul (`RGB(0, 120, 215)`, espessura `2.0f`) quando focado.

### `oosui::Label` e `oosui::LinkLabel`
- `Label` possui altura padrão `25` px, alinhamento configurável via `setAlignment(Gdiplus::StringAlignment)` (`StringAlignmentNear`, `StringAlignmentCenter`, `StringAlignmentFar`) e transparência configurável via `setTransparent(bool)` (padrão `true`, desenhando o fundo do pai com `DrawThemeParentBackground`).
- `LinkLabel` herda de `Label` e cria um controle nativo `SysLink` do Windows, aceitando marcação HTML `<a>`:
  ```cpp
  LinkLabel link("Visite a <a href=\"https://example.com\">página do projeto</a>");
  ```
  Ao clicar ou pressionar `Enter` com foco no link, o `Panel` abre a URL automaticamente via `ShellExecuteW`.

### `oosui::Input` e `oosui::Output`
- `Input` combina um rótulo estático opcional (`m_label`) acima de um controle `EDIT` (`m_editHeight`, padrão `25` px).
- A altura total do componente (`m_height`) é recalculada em `updateFont()` como `m_editHeight + m_labelHeight`, onde `m_labelHeight` é `0` (se rótulo vazio) ou `heightPx + 4`.
- Métodos principais: `setLabel(...)`, `setText(...)`, `getText()` (`std::string` em UTF-8), `getTextW()` (`std::wstring`).
- `Output` herda de `Input` e aplica `EM_SETREADONLY` como `TRUE` na criação; permite alternar dinamicamente com `setReadOnly(bool)`.

### `oosui::Table`
Controle tabular avançado baseado em `WC_LISTVIEWW` em modo relatório (`LVS_REPORT`) com linhas de grade (`LVS_EX_GRIDLINES`) e seleção de linha inteira (`LVS_EX_FULLROWSELECT`). Dimensões padrão: `width = 300`, `height = 200`.

- **Estrutura de colunas**: a coluna `0` do ListView (largura `40` px) é reservada ao cabeçalho das linhas; as colunas de dados do usuário (`0..m_cols-1`) ocupam os índices `1..m_cols` do ListView (largura inicial `100` px cada).
- **Gerenciamento de colunas e linhas**:
  - `addColumn(header)` / `removeColumn(index)`: se `header` for vazio, gera letras estilo planilha (`A`, `B`, ..., `Z`, `AA`, ... via `indexToLetter()`).
  - `addRow(header)` / `removeRow(index)`: se `header` for vazio, gera numeração sequencial baseada em `1` (`"1"`, `"2"`, ...).
  - `setColumnHeader(col, text)` / `setRowHeader(row, text)`.
  - `getRowCount()` / `getColumnCount()`.
- **Acesso a células**:
  - `setCellText(row, col, text)` (`std::wstring` ou `std::string`).
  - `getCellTextW(row, col)` / `getCellText(row, col)`.
- **Seleção e Cursor lógico**:
  - `selectRow(int row)`: seleciona visualmente a linha e garante visibilidade (`ListView_EnsureVisible`).
  - `setCursor(row, col)`, `getCursorRow()`, `getCursorCol()`, `moveCursor(dRow = 0, dCol = 1)` (com quebra automática entre colunas/linhas) e `isCursorAtEnd()` (`m_cursorRow >= m_rows`).

---

## Utilitários e Diálogos {#cpp_utils}

- `oosui::ShowMessage(HWND hwnd, msg, title)`: exibe uma caixa de diálogo modal com botão OK (`MessageBoxW`). Aceita `std::string` ou `std::wstring`.
- `oosui::utils::to_wstring(const std::string&)` e `oosui::utils::to_string(const std::wstring&)`: conversão entre strings multibyte (UTF-8 / ACP) e UTF-16.
- `oosui::GDIPlusManager`: singleton gerenciado automaticamente por `Window`; expõe `getInstance()` e `isAvailable()`.
