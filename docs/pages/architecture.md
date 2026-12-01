# Arquitetura Interna e Ciclo de Vida {#architecture}

@tableofcontents

Esta página detalha o funcionamento interno da biblioteca SUI, incluindo sua estrutura em camadas, hierarquia de classes, mecanismo de construção automática, fluxo de mensagens Win32 e regras de gerenciamento de memória.

---

## Arquitetura em Duas Camadas {#arch_layers}

A SUI separa a interface de programação em dois níveis:

```
+-------------------------------------------------------------+
|  Aplicação em C (sui.h)      |  Aplicação em C++ (oosui.hpp)|
+------------------------------+------------------------------+
|  Bridge C -> C++ (sui.cpp)   |                              |
|  - SUI_t / ButtonContext     |                              |
|  - sui_scanf / sui_printf    |                              |
+------------------------------+------------------------------+
|           Núcleo Orientado a Objetos (oosui.cpp)            |
|  Window, Panel, VerticalLayout, Button, Label, LinkLabel,   |
|  Input, Output, Table, GDIPlusManager, utils                |
+-------------------------------------------------------------+
|        API Nativa Windows (Win32 / GDI+ / DWM / ComCtl32)   |
+-------------------------------------------------------------+
```

- A camada **`sui.h` / `sui.cpp`** atua como fachada procedural (`extern "C"`), mantendo o tipo opaco `::SUI` (`struct SUI_t*`), um mapa `std::map<int, oosui::Component*>` indexado por IDs inteiros e uma lista de contextos `ButtonContext*` para encaminhar cliques da convenção C++ (`Component&, void*`) para callbacks C (`int (*)(SUI)`).
- A camada **`oosui.hpp` / `oosui.cpp`** encapsula controles nativos do Windows (`HWND`), desenho customizado com GDI+, temas visuais (`uxtheme`), efeito DWM (`dwmapi`), fontes proporcionais ao DPI e layout automático.

---

## Hierarquia de Classes C++ {#arch_hierarchy}

Todas as classes e funções C++ residem no namespace `oosui`:

- `oosui::Component` — classe base abstrata para todo elemento visual (gerencia posição, tamanho, cores, fonte, `HWND` e pincel de fundo).
  - `oosui::Panel` — contêiner de componentes que registra a classe de janela `OOSUI_PanelClass`, roteia mensagens Win32 e aplica um `oosui::Layout`.
    - `oosui::Window` — janela principal top-level (`WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN`), aplica DWM e encerra o loop de mensagens em `WM_DESTROY`.
  - `oosui::Button` — botão *owner-drawn* (`BUTTON` + `BS_OWNERDRAW | WS_TABSTOP`) desenhado via GDI+ e com suporte a callback de clique.
  - `oosui::Label` — rótulo *owner-drawn* (`STATIC` + `SS_OWNERDRAW | SS_NOTIFY`) com suporte a alinhamento, fundo transparente e ClearType.
    - `oosui::LinkLabel` — rótulo interativo nativo (`SysLink` + `LWS_TRANSPARENT | WS_TABSTOP`) capaz de abrir URLs via `ShellExecuteW`.
  - `oosui::Input` — componente composto por um rótulo opcional (`STATIC`) acima de uma caixa de edição (`EDIT` com `WS_EX_CLIENTEDGE`).
    - `oosui::Output` — especialização de `Input` configurada automaticamente como somente leitura (`EM_SETREADONLY`).
  - `oosui::Table` — grade tabular baseada em `WC_LISTVIEWW` (`LVS_REPORT | LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT`) com cabeçalhos de linha e coluna e cursor lógico.
- `oosui::Layout` — interface abstrata para algoritmos de posicionamento de filhos dentro de um `oosui::Panel`.
  - `oosui::VerticalLayout` — empilha componentes verticalmente com espaçamento, margens e largura automática configuráveis.
- `oosui::GDIPlusManager` — singleton responsável por inicializar/finalizar o GDI+ e registrar as classes de controles comuns (`ICC_LINK_CLASS | ICC_LISTVIEW_CLASSES`).

---

## Pilha de Construção Automática {#arch_building_stack}

Um dos diferenciais da camada `oosui` é dispensar chamadas manuais repetidas a `addComponent()`:

1. Ao construir um `oosui::Panel` (ou `oosui::Window`, que herda de `Panel`), o construtor instancia `new VerticalLayout()` e chama `Panel::startBuilding()`, empilhando `this` em `Panel::getActivePanelsStack()`.
2. Ao construir qualquer `oosui::Component`, seu construtor consulta `Panel::getActivePanel()`. Caso exista um painel ativo no topo da pilha (e não seja o próprio componente), chama automaticamente `activePanel->addComponent(this)`.
3. Ao chamar `Panel::addComponent()`:
   - Componentes sem cor de fundo customizada (`!hasCustomBgColor()`) herdam `m_bgColor` do painel (com `explicitOverride = false`).
   - Componentes sem cor de texto customizada (`!hasCustomTextColor()`) herdam `m_textColor` do painel (com `explicitOverride = false`).
   - Componentes sem fonte customizada (`!hasCustomFont()`) herdam `m_fontFamily`, `m_fontSize` e `m_fontStyle` do painel (com `explicitOverride = false`).
   - Se o `HWND` do painel já existir, `comp->create()` é chamado imediatamente.
   - `Panel::updateLayout()` recalcula posições e tamanhos conforme o `Layout` atual.
4. Ao chamar `Window::show()`, `endBuilding()` remove a janela da pilha ativa antes da criação dos `HWND`s. O destrutor `Panel::~Panel()` também garante a remoção da pilha via `endBuilding()`.

> **Atenção:** Se você criar painéis aninhados (`Panel` dentro de `Window`), o painel interno passa a ser o painel ativo na pilha até que `panelInterno.endBuilding()` seja chamado ou o painel interno seja destruído.

---

## Ciclo de Vida Win32 e Loop de Eventos {#arch_lifecycle}

### Criação Diferida de Janelas (`HWND`)

No modelo OOSUI, os objetos C++ (`Window`, `Button`, `Input`, etc.) podem ser configurados antes que qualquer `HWND` do Windows exista:

1. Durante a construção dos objetos, apenas o estado lógico (texto, dimensões, cores, fontes, linhas/colunas da tabela) é armazenado nos membros da classe.
2. Quando `Window::show()` é invocado:
   - Chama `endBuilding()`.
   - Se `!m_hwnd`, chama `Window::create(NULL, 0)`, que:
     - Registra a classe Win32 `OOSUI_PanelClass` (se ainda não registrada).
     - Cria a janela principal via `CreateWindowExW` com `WS_EX_CONTROLPARENT` e `WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN`.
     - Executa `applyDWM()` (`DwmEnableBlurBehindWindow(m_hwnd, NULL)`).
     - Percorre `m_components` chamando `comp->create(m_hwnd, childId++)` com IDs sequenciais iniciando em `1`.
     - Executa `Window::adjustToContent()`, calculando a altura necessária para abrigar todos os componentes mais margens e bordas da janela (`AdjustWindowRectEx`).
   - Exibe a janela (`ShowWindow(m_hwnd, SW_SHOW)` e `UpdateWindow(m_hwnd)`) e foca o primeiro controle navegável (`focusFirstComponent()`).
3. `Window::runEventLoop()` executa o loop clássico `GetMessage(&msg, NULL, 0, 0)` passando cada mensagem por `IsDialogMessage(m_hwnd, &msg)` antes de `TranslateMessage()` e `DispatchMessage()`, garantindo navegação por teclado (`Tab` / `Shift+Tab`) entre controles com `WS_TABSTOP`.
4. Ao fechar a janela, `Window::WndProc` intercepta `WM_DESTROY` e chama `PostQuitMessage(0)`, encerrando `runEventLoop()`.

### Roteamento de Mensagens em `Panel::WndProc`

`Panel::StaticWndProc` associa o ponteiro `Panel*` ao `HWND` em `WM_NCCREATE` usando `SetWindowLongPtr(..., GWLP_USERDATA, ...)` e delega todas as mensagens para `Panel::WndProc`:

| Mensagem Win32 | Ação executada |
|---|---|
| `WM_SETFOCUS` | Move o foco para o primeiro controle filho com `WS_TABSTOP` via `GetNextDlgTabItem`. |
| `WM_ERASEBKGND` | Preenche a área cliente com `m_bgBrush`. |
| `WM_CTLCOLORSTATIC` / `WM_CTLCOLOREDIT` | Localiza o componente via `handlesHWND(hCtl)` e delega a `onCtlColor()`; caso contrário usa `TRANSPARENT` e `m_bgBrush`. |
| `WM_DRAWITEM` | Localiza o componente via `getHWND() == dis->hwndItem` e chama `comp->draw(dis)` (usado por `Button` e `Label`). |
| `WM_COMMAND` | Se `HIWORD(wParam) == BN_CLICKED`, localiza o componente pelo `HWND` e chama `comp->triggerClick()`. |
| `WM_NOTIFY` | Se `NM_CLICK` ou `NM_RETURN` vier de um componente (`LinkLabel`), abre `pNMLink->item.szUrl` com `ShellExecuteW(NULL, L"open", ...)`. |
| `WM_SIZE` | Atualiza `m_width` e `m_height` com `LOWORD`/`HIWORD` de `lParam` e chama `updateLayout()`. |

---

## Gerenciamento de Memória e Propriedade (Ownership) {#arch_memory}

As duas camadas adotam modelos distintos de propriedade de memória:

- **Na API C (`sui.cpp`)**:
  - `sui_new()` aloca `SUI_t` e `oosui::Window` dinamicamente com `new`.
  - `sui_valueinput()`, `sui_valueoutput()` e `sui_button()` alocam `Input`, `Output` e `Button` com `new` e os armazenam em `ui->components[id]`.
  - `sui_setcallback()` aloca `ButtonContext` com `new` e o armazena em `ui->btn_contexts`.
  - **`sui_run(&ui)` é obrigatório para liberar recursos**: após `runEventLoop()` terminar, ele executa `delete` em todos os componentes de `ui->components`, todos os contextos em `ui->btn_contexts`, em `ui->window` e no próprio `ui`, definindo `*ui_ptr = nullptr`.
- **Na API C++ (`oosui.hpp` / `oosui.cpp`)**:
  - `Panel::~Panel()` **deleta `m_layout`**, mas **não deleta** os ponteiros em `m_components`. Componentes em C++ normalmente são declarados como variáveis automáticas (na pilha, como em `table.cpp`), ou gerenciados manualmente pelo chamador se alocados com `new`.
  - `Panel::setLayout(Layout* layout)` deleta o layout anterior caso `m_layout && m_layout != layout`, assumindo posse do novo ponteiro.
  - `Component::~Component()` libera `m_bgBrush` e destrói `m_hwnd` (`DestroyWindow`) se ainda existir.
  - `Label::~Label()` e `Input::~Input()` liberam seus respectivos `HFONT` (`m_hFont`), e `Input::~Input()` também libera `m_editBgBrush`.

---

## Codificação de Texto (UTF-8, ANSI e UTF-16) {#arch_encoding}

Internamente, toda a camada OOSUI utiliza `std::wstring` (UTF-16) e chamadas Unicode Win32 (`CreateWindowExW`, `SetWindowTextW`, `MessageBoxW`, `LVCOLUMNW`, `LVITEMW`), garantidas pela definição `#define UNICODE` em `oosui.hpp`.

As sobrecargas que recebem `const std::string&` convertem o texto com `oosui::utils::to_wstring()`:
1. Primeiro tenta decodificar como **UTF-8 estrito** (`MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, ...)`).
2. Se houver sequência inválida para UTF-8 (por exemplo, um arquivo-fonte salvo em Windows-1252 / ISO-8859-1 como `basic.c`), faz *fallback* automático para a página de códigos ANSI do sistema (`CP_ACP`).

O caminho inverso (`oosui::utils::to_string()`) converte `std::wstring` para `std::string` em **UTF-8** (`CP_UTF8`).
