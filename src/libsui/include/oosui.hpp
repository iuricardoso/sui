/**
 * @file oosui.hpp
 * @brief Interface orientada a objetos em C++ da biblioteca SUI (OOSUI — Object-Oriented SUI).
 *
 * @details
 * Declara o namespace @ref oosui e todos os componentes visuais, gerenciadores de layout,
 * infraestrutura Win32/GDI+/DWM e utilitários de conversão de strings que formam o núcleo
 * da biblioteca SUI.
 *
 * Em compiladores MSVC (`_MSC_VER`), as diretivas `#pragma comment(lib, ...)` vinculam
 * automaticamente `gdiplus.lib`, `dwmapi.lib`, `user32.lib`, `gdi32.lib`, `uxtheme.lib`,
 * `comctl32.lib` e `shell32.lib`. Em MinGW/GCC, essas bibliotecas devem ser informadas
 * via flags de linker (`-lgdiplus -ldwmapi -lgdi32 -luser32 -luxtheme -lcomctl32 -lshell32`).
 *
 * @see sui.h
 * @see oosui.cpp
 * @see cpp_api_guide
 */

#ifndef OOSUI_HPP
#define OOSUI_HPP

/**
 * @brief Garante que a API Win32 utilize versões Unicode (`W`) por padrão.
 */
#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <uxtheme.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#endif

/**
 * @defgroup oosui_core Núcleo e Ciclo de Vida (OOSUI)
 * @brief Classes fundamentais, janela principal, contêiner, diálogos e inicialização GDI+.
 */

/**
 * @defgroup oosui_controls Controles Visuais (OOSUI)
 * @brief Componentes interativos e de exibição derivados de oosui::Component.
 */

/**
 * @defgroup oosui_layouts Gerenciamento de Layout (OOSUI)
 * @brief Interfaces e implementações para posicionamento automático de componentes.
 */

/**
 * @defgroup oosui_utils Utilitários de String e Encoding
 * @brief Funções auxiliares de conversão entre UTF-8 / ANSI e UTF-16.
 */

/**
 * @brief Namespace principal da camada orientada a objetos da biblioteca SUI.
 *
 * @details
 * Agrupa componentes de interface gráfica (`Component`, `Panel`, `Window`, `Button`,
 * `Label`, `LinkLabel`, `Input`, `Output`, `Table`), layouts (`Layout`, `VerticalLayout`),
 * gerenciamento de GDI+ (`GDIPlusManager`), diálogos (`ShowMessage`) e utilitários (`utils`).
 */
namespace oosui {

/**
 * @ingroup oosui_utils
 * @brief Subnamespace com utilitários de conversão de codificação de texto.
 */
namespace utils {
    /**
     * @brief Converte uma `std::string` multibyte para `std::wstring` (UTF-16).
     *
     * @details
     * Tenta inicialmente decodificar `str` como UTF-8 estrito usando
     * `MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, ...)`. Caso existam
     * sequências inválidas em UTF-8 (como arquivos salvos em Windows-1252 / Latin-1),
     * realiza fallback automático para a página de códigos ANSI padrão do sistema (`CP_ACP`).
     *
     * @param str String de entrada (UTF-8 ou ANSI). Se vazia, retorna `L""`.
     * @return String convertida em UTF-16 (`std::wstring`).
     */
    std::wstring to_wstring(const std::string& str);

    /**
     * @brief Converte uma `std::wstring` (UTF-16) para `std::string` codificada em UTF-8.
     *
     * @details
     * Utiliza `WideCharToMultiByte(CP_UTF8, 0, ...)` para gerar uma representação UTF-8
     * sem perdas de caracteres Unicode.
     *
     * @param wstr String UTF-16 de entrada. Se vazia, retorna `""`.
     * @return String codificada em UTF-8 (`std::string`).
     */
    std::string to_string(const std::wstring& wstr);
}

/**
 * @ingroup oosui_core
 * @brief Exibe uma caixa de mensagem modal do Windows (`MessageBoxW`) a partir de strings `std::string`.
 *
 * @details
 * Converte `msg` e `title` via @ref utils::to_wstring e delega para a sobrecarga
 * Unicode @ref ShowMessage(HWND, const std::wstring&, const std::wstring&).
 *
 * @param hwnd Handle da janela proprietária (`HWND`), ou `NULL` para janela sem pai.
 * @param msg Texto do corpo da mensagem (UTF-8 ou ANSI).
 * @param title Título da barra da caixa de diálogo (UTF-8 ou ANSI).
 */
void ShowMessage(HWND hwnd, const std::string& msg, const std::string& title);

/**
 * @ingroup oosui_core
 * @brief Exibe uma caixa de mensagem modal do Windows (`MessageBoxW`) com strings Unicode (`std::wstring`).
 *
 * @param hwnd Handle da janela proprietária (`HWND`), ou `NULL` para janela sem pai.
 * @param msg Texto do corpo da mensagem em UTF-16.
 * @param title Título da barra da caixa de diálogo em UTF-16.
 */
void ShowMessage(HWND hwnd, const std::wstring& msg, const std::wstring& title);

class Panel;

/**
 * @ingroup oosui_core
 * @brief Singleton responsável pelo ciclo de vida do GDI+ e inicialização de Common Controls.
 *
 * @details
 * Garante que `Gdiplus::GdiplusStartup` e `InitCommonControlsEx` (com `ICC_LINK_CLASS`
 * e `ICC_LISTVIEW_CLASSES`) sejam executados uma única vez antes da criação de controles
 * `Button`, `Label`, `LinkLabel` ou `Table`. No encerramento do processo, o destrutor
 * chama `Gdiplus::GdiplusShutdown` caso a inicialização tenha sido bem-sucedida.
 *
 * É automaticamente inicializado pelo construtor de @ref Window.
 */
class GDIPlusManager {
private:
    ULONG_PTR token = 0; ///< Token retornado por `GdiplusStartup` para posterior encerramento.
    bool active = false; ///< Indica se o subsistema GDI+ foi inicializado com sucesso.

    /**
     * @brief Construtor privado do singleton.
     * @details Inicia o GDI+ e registra as classes `SysLink` e `ListView` via `InitCommonControlsEx`.
     */
    GDIPlusManager();

public:
    /**
     * @brief Destrutor que encerra o GDI+ (`GdiplusShutdown`) se `active` for `true`.
     */
    ~GDIPlusManager();

    /**
     * @brief Obtém a instância única (singleton) do `GDIPlusManager`.
     * @return Referência para a instância estática global.
     */
    static GDIPlusManager& getInstance();

    /**
     * @brief Informa se o subsistema GDI+ está ativo e disponível para renderização.
     * @return `true` se `GdiplusStartup` retornou `Gdiplus::Ok`; `false` caso contrário.
     */
    bool isAvailable() const;
};

/**
 * @ingroup oosui_core
 * @brief Classe base abstrata de todos os componentes visuais da biblioteca OOSUI.
 *
 * @details
 * Encapsula o handle nativo `HWND`, geometria (`m_x`, `m_y`, `m_width`, `m_height`),
 * texto (`m_text`), pincel e cores de fundo/texto, configuração tipográfica e flags
 * de sobrescrita explícita para herança de estilo a partir de um @ref Panel pai.
 *
 * Ao ser construído, todo `Component` verifica `Panel::getActivePanel()` e, caso haja
 * um painel em construção distinto de `this`, registra-se automaticamente nele via
 * `Panel::addComponent(this)`.
 */
class Component {
protected:
    HWND m_hwnd = nullptr;                       ///< Handle nativo da janela/controle Win32 associado (`nullptr` antes de create()).
    int m_x;                                     ///< Coordenada horizontal (em pixels) relativa ao contêiner pai.
    int m_y;                                     ///< Coordenada vertical (em pixels) relativa ao contêiner pai.
    int m_width;                                 ///< Largura do componente em pixels.
    int m_height;                                ///< Altura do componente em pixels.
    COLORREF m_bgColor = RGB(240, 240, 240);     ///< Cor de fundo padrão (`RGB(240, 240, 240)`).
    COLORREF m_textColor = RGB(0, 0, 0);         ///< Cor de texto padrão (`RGB(0, 0, 0)`).
    std::wstring m_text;                         ///< Texto ou título principal associado ao componente.
    HBRUSH m_bgBrush = nullptr;                  ///< Pincel sólido Win32 correspondente a `m_bgColor`.

    std::wstring m_fontFamily = L"Segoe UI";     ///< Família da fonte utilizada (padrão `L"Segoe UI"`).
    float m_fontSize = 12.0f;                    ///< Tamanho da fonte em pontos (padrão `12.0f`).
    int m_fontStyle = Gdiplus::FontStyleRegular; ///< Estilo da fonte GDI+ (padrão `Gdiplus::FontStyleRegular`).

    bool m_hasCustomBgColor = false;             ///< Indica se a cor de fundo foi definida explicitamente pelo usuário.
    bool m_hasCustomTextColor = false;           ///< Indica se a cor do texto foi definida explicitamente pelo usuário.
    bool m_hasCustomFont = false;                ///< Indica se a fonte foi definida explicitamente pelo usuário.

public:
    /**
     * @brief Constrói um componente base com geometria inicial e auto-registro no painel ativo.
     *
     * @details
     * Cria `m_bgBrush` com a cor padrão e, se existir um painel ativo em
     * `Panel::getActivePanel()` diferente de `this`, chama `activePanel->addComponent(this)`.
     *
     * @param x Posição X inicial em pixels (padrão `0`).
     * @param y Posição Y inicial em pixels (padrão `0`).
     * @param width Largura inicial em pixels (padrão `0`).
     * @param height Altura inicial em pixels (padrão `0`).
     */
    Component(int x = 0, int y = 0, int width = 0, int height = 0);

    /**
     * @brief Destrutor virtual; libera `m_bgBrush` e destrói `m_hwnd` se existir.
     */
    virtual ~Component();

    /**
     * @brief Atualiza os recursos nativos de fonte (`HFONT`) e métricas dependentes da fonte.
     * @details Implementação padrão vazia na classe base; sobrescrita por `Label` e `Input`.
     */
    virtual void updateFont();

    /**
     * @brief Concede o foco de teclado ao componente (`SetFocus(m_hwnd)`).
     */
    virtual void focus();

    /**
     * @brief Move o componente para as coordenadas especificadas.
     * @param x Nova coordenada X em pixels.
     * @param y Nova coordenada Y em pixels.
     */
    virtual void setPosition(int x, int y);

    /**
     * @brief Redimensiona o componente.
     * @param width Nova largura em pixels.
     * @param height Nova altura em pixels.
     */
    virtual void setSize(int width, int height);

    /**
     * @brief Define a cor de fundo do componente e recria `m_bgBrush`.
     * @param color Nova cor `COLORREF` (ex.: `RGB(255, 255, 255)`).
     * @param explicitOverride Se `true`, marca `m_hasCustomBgColor = true` para impedir
     *                         sobrescrita automática pelo painel pai.
     */
    virtual void setBgColor(COLORREF color, bool explicitOverride = true);

    /**
     * @brief Define a cor do texto do componente.
     * @param color Nova cor `COLORREF`.
     * @param explicitOverride Se `true`, marca `m_hasCustomTextColor = true` para impedir
     *                         sobrescrita automática pelo painel pai.
     */
    virtual void setTextColor(COLORREF color, bool explicitOverride = true);

    /**
     * @brief Configura a fonte do componente utilizando nome de família em `std::wstring`.
     * @param family Nome da família tipográfica (ex.: `L"Segoe UI"`).
     * @param size Tamanho da fonte em pontos.
     * @param style Combinação de flags `Gdiplus::FontStyle` (padrão `Gdiplus::FontStyleRegular`).
     * @param explicitOverride Se `true`, marca `m_hasCustomFont = true`.
     */
    virtual void setFont(const std::wstring& family, float size, int style = Gdiplus::FontStyleRegular, bool explicitOverride = true);

    /**
     * @brief Sobrecarga de setFont() que aceita família tipográfica em `std::string`.
     * @param family Nome da família tipográfica (UTF-8 ou ANSI).
     * @param size Tamanho da fonte em pontos.
     * @param style Combinação de flags `Gdiplus::FontStyle` (padrão `Gdiplus::FontStyleRegular`).
     * @param explicitOverride Se `true`, marca `m_hasCustomFont = true`.
     */
    virtual void setFont(const std::string& family, float size, int style = Gdiplus::FontStyleRegular, bool explicitOverride = true);

    /**
     * @brief Manipulador chamado pelo painel pai durante `WM_CTLCOLORSTATIC` e `WM_CTLCOLOREDIT`.
     *
     * @param hdc Contexto de dispositivo do controle.
     * @param hCtl Handle `HWND` do controle sendo pintado.
     * @param msg Código da mensagem (`WM_CTLCOLORSTATIC` ou `WM_CTLCOLOREDIT`).
     * @param parentBrush Pincel de fundo do painel pai.
     * @return Pincel (`HBRUSH`) a ser usado pelo Windows para preencher o fundo do controle.
     */
    virtual HBRUSH onCtlColor(HDC hdc, HWND hCtl, UINT msg, HBRUSH parentBrush);

    /** @brief Indica se a cor de fundo foi customizada explicitamente. @return `true` se customizada. */
    bool hasCustomBgColor() const;

    /** @brief Indica se a cor do texto foi customizada explicitamente. @return `true` se customizada. */
    bool hasCustomTextColor() const;

    /** @brief Indica se a fonte foi customizada explicitamente. @return `true` se customizada. */
    bool hasCustomFont() const;

    /** @brief Retorna a cor de fundo atual (`m_bgColor`). @return Valor `COLORREF`. */
    COLORREF getBgColor() const;

    /** @brief Retorna a cor de texto atual (`m_textColor`). @return Valor `COLORREF`. */
    COLORREF getTextColor() const;

    /** @brief Retorna o nome da família da fonte atual. @return `std::wstring` da família. */
    std::wstring getFontFamily() const;

    /** @brief Retorna o tamanho da fonte em pontos. @return Tamanho em `float`. */
    float getFontSize() const;

    /** @brief Retorna as flags de estilo da fonte (`Gdiplus::FontStyle`). @return Estilo inteiro. */
    int getFontStyle() const;

    /** @brief Retorna o pincel de fundo (`HBRUSH`) atual. @return Handle `HBRUSH`. */
    HBRUSH getBgBrush() const;

    /** @brief Retorna o handle nativo `HWND` do componente (`nullptr` se ainda não criado). @return `HWND`. */
    HWND getHWND() const;

    /** @brief Retorna a coordenada horizontal X em pixels. @return Posição X. */
    int getX() const;

    /** @brief Retorna a coordenada vertical Y em pixels. @return Posição Y. */
    int getY() const;

    /** @brief Retorna a largura do componente em pixels. @return Largura. */
    int getWidth() const;

    /** @brief Retorna a altura do componente em pixels. @return Altura. */
    int getHeight() const;

    /**
     * @brief Verifica se um determinado `HWND` pertence a este componente.
     * @details Útil para componentes compostos (como `Input`, que possui `m_hwnd` e `m_labelHwnd`).
     * @param hwnd Handle Win32 consultado.
     * @return `true` se `hwnd` pertence ao componente; `false` caso contrário.
     */
    virtual bool handlesHWND(HWND hwnd) const;

    /**
     * @brief Cria o(s) controle(s) Win32 subjacente(s) dentro da janela pai.
     * @param parentHwnd Handle `HWND` do contêiner pai (`NULL` para janela top-level).
     * @param id Identificador numérico de controle filho (`HMENU`).
     */
    virtual void create(HWND parentHwnd, int id) = 0;

    /**
     * @brief Realiza desenho customizado para controles *owner-drawn* em resposta a `WM_DRAWITEM`.
     * @param dis Ponteiro para `DRAWITEMSTRUCT` fornecido pelo Windows.
     */
    virtual void draw(LPDRAWITEMSTRUCT dis);

    /**
     * @brief Dispara a ação de clique associada ao componente (usado em `WM_COMMAND` / `BN_CLICKED`).
     */
    virtual void triggerClick();
};

/**
 * @ingroup oosui_layouts
 * @brief Interface abstrata para estratégias de posicionamento de componentes dentro de um @ref Panel.
 */
class Layout {
public:
    /** @brief Destrutor virtual padrão. */
    virtual ~Layout() = default;

    /**
     * @brief Recalcula posições e dimensões dos componentes filhos de `panel`.
     * @param panel Ponteiro para o painel cujos filhos serão organizados.
     */
    virtual void update(Panel* panel) = 0;
};

/**
 * @ingroup oosui_core
 * @brief Contêiner visual capaz de agrupar componentes filhos, propagar estilos e gerenciar layouts.
 *
 * @details
 * Registra e utiliza a classe de janela Win32 `OOSUI_PanelClass`. Ao ser construído,
 * cria um `VerticalLayout` padrão e insere-se na pilha de construção automática
 * (`startBuilding()`). Também atua como roteador central de mensagens Win32 para
 * seus filhos (`WM_CTLCOLOR*`, `WM_DRAWITEM`, `WM_COMMAND`, `WM_NOTIFY`, `WM_SIZE`, `WM_SETFOCUS`).
 */
class Panel : public Component {
protected:
    std::vector<Component*> m_components; ///< Lista ordenada de componentes filhos adicionados ao painel.
    Layout* m_layout = nullptr;           ///< Estratégia de layout ativa (possuída e liberada pelo painel).

    /**
     * @brief Retorna a pilha global estática de painéis atualmente em modo de construção.
     * @return Referência para o `std::vector<Panel*>` interno.
     */
    static std::vector<Panel*>& getActivePanelsStack();

    /**
     * @brief Registra a classe de janela Win32 `OOSUI_PanelClass` uma única vez no processo.
     */
    void registerClass();

    /**
     * @brief Procedimento de janela estático passado à `WNDCLASSEXW`.
     * @details Associa o ponteiro `Panel*` ao `HWND` via `GWLP_USERDATA` em `WM_NCCREATE`
     *          e encaminha todas as mensagens para `WndProc()`.
     * @param hwnd Handle da janela.
     * @param msg Código da mensagem Win32.
     * @param wParam Primeiro parâmetro da mensagem.
     * @param lParam Segundo parâmetro da mensagem.
     * @return Resultado `LRESULT` processado por `WndProc()` ou `DefWindowProc`.
     */
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    /**
     * @brief Procedimento de janela virtual que trata eventos e notificações dos filhos do painel.
     * @param msg Código da mensagem Win32.
     * @param wParam Primeiro parâmetro da mensagem.
     * @param lParam Segundo parâmetro da mensagem.
     * @return Resultado `LRESULT` conforme a mensagem tratada.
     */
    virtual LRESULT WndProc(UINT msg, WPARAM wParam, LPARAM lParam);

public:
    /**
     * @brief Constrói um painel com layout vertical padrão e o ativa na pilha de construção.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `0`).
     */
    Panel(int x = 0, int y = 0, int width = 0, int height = 0);

    /**
     * @brief Destrutor virtual; libera `m_layout` e remove o painel da pilha ativa via endBuilding().
     * @note Os componentes em `m_components` não são deletados pelo destrutor de `Panel`.
     */
    virtual ~Panel();

    /**
     * @brief Move o foco de teclado para o primeiro filho navegável (`GetNextDlgTabItem`).
     * @return `true` se um controle filho recebeu foco; `false` caso contrário.
     */
    virtual bool focusFirstComponent();

    /**
     * @brief Foca o primeiro componente filho ou, se não houver, o próprio painel.
     */
    void focus() override;

    /**
     * @brief Empilha este painel como alvo ativo para auto-registro de novos componentes.
     */
    void startBuilding();

    /**
     * @brief Remove este painel da pilha de painéis ativos em construção.
     */
    void endBuilding();

    /**
     * @brief Retorna o painel no topo da pilha de construção automática, ou `nullptr` se vazia.
     * @return Ponteiro para o `Panel` ativo ou `nullptr`.
     */
    static Panel* getActivePanel();

    /**
     * @brief Ajusta a altura útil do painel de acordo com a soma das alturas dos filhos.
     */
    virtual void adjustToContent();

    /**
     * @brief Define a cor de fundo do painel e a propaga aos filhos sem cor customizada.
     * @param color Nova cor `COLORREF`.
     * @param explicitOverride Se `true`, marca customização explícita no painel.
     */
    void setBgColor(COLORREF color, bool explicitOverride = true) override;

    /**
     * @brief Define a cor do texto do painel e a propaga aos filhos sem cor customizada.
     * @param color Nova cor `COLORREF`.
     * @param explicitOverride Se `true`, marca customização explícita no painel.
     */
    void setTextColor(COLORREF color, bool explicitOverride = true) override;

    /**
     * @brief Define a fonte do painel (`std::wstring`) e a propaga aos filhos sem fonte customizada.
     * @param family Nome da família tipográfica.
     * @param size Tamanho em pontos.
     * @param style Estilo `Gdiplus::FontStyle`.
     * @param explicitOverride Se `true`, marca customização explícita no painel.
     */
    void setFont(const std::wstring& family, float size, int style = Gdiplus::FontStyleRegular, bool explicitOverride = true) override;

    /**
     * @brief Sobrecarga de setFont() com família em `std::string`.
     * @param family Nome da família tipográfica (UTF-8 ou ANSI).
     * @param size Tamanho em pontos.
     * @param style Estilo `Gdiplus::FontStyle`.
     * @param explicitOverride Se `true`, marca customização explícita no painel.
     */
    void setFont(const std::string& family, float size, int style = Gdiplus::FontStyleRegular, bool explicitOverride = true) override;

    /**
     * @brief Substitui a estratégia de layout do painel e executa updateLayout().
     * @details Se já houver um layout anterior diferente de `layout`, ele é deletado.
     * @param layout Novo ponteiro `Layout*` (o painel assume a posse do objeto).
     */
    void setLayout(Layout* layout);

    /**
     * @brief Retorna o ponteiro para o layout atualmente associado ao painel.
     * @return Ponteiro `Layout*`.
     */
    Layout* getLayout() const;

    /**
     * @brief Solicita ao layout atual que reposicione e redimensione os componentes do painel.
     */
    void updateLayout();

    /**
     * @brief Retorna a lista constante de componentes filhos registrados no painel.
     * @return Referência constante para `std::vector<Component*>`.
     */
    const std::vector<Component*>& getComponents() const;

    /**
     * @brief Adiciona manualmente um componente ao painel, se ainda não estiver registrado.
     *
     * @details
     * Herda cores e fonte do painel caso o componente não possua customizações próprias,
     * cria o `HWND` imediatamente se o painel já tiver sido criado e chama updateLayout().
     *
     * @param comp Ponteiro para o componente a ser adicionado (ignorado se `nullptr` ou duplicado).
     */
    void addComponent(Component* comp);

    /**
     * @brief Cria o `HWND` filho do painel, cria todos os componentes filhos e chama adjustToContent().
     * @param parentHwnd Handle `HWND` da janela ou painel pai.
     * @param id Identificador numérico do controle filho.
     */
    void create(HWND parentHwnd, int id) override;
};

/**
 * @ingroup oosui_core
 * @brief Janela principal top-level da aplicação OOSUI.
 *
 * @details
 * Especialização de @ref Panel com estilo `WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN`,
 * inicialização automática de @ref GDIPlusManager, aplicação de DWM (`applyDWM()`),
 * loop de mensagens com suporte a navegação `Tab` (`IsDialogMessage`) e encerramento
 * da aplicação em `WM_DESTROY` (`PostQuitMessage(0)`).
 */
class Window : public Panel {
protected:
    /**
     * @brief Trata `WM_DESTROY` enviando `PostQuitMessage(0)` e delega demais mensagens a Panel::WndProc().
     * @param msg Código da mensagem Win32.
     * @param wParam Primeiro parâmetro da mensagem.
     * @param lParam Segundo parâmetro da mensagem.
     * @return Resultado `LRESULT`.
     */
    LRESULT WndProc(UINT msg, WPARAM wParam, LPARAM lParam) override;

    /**
     * @brief Aplica efeito DWM na janela por meio de `DwmEnableBlurBehindWindow(m_hwnd, NULL)`.
     */
    void applyDWM();

public:
    /**
     * @brief Constrói uma janela principal com título Unicode (`std::wstring`).
     * @details Inicializa o singleton `GDIPlusManager` e empilha a janela na construção automática.
     * @param title Título exibido na barra da janela.
     * @param x Coordenada X inicial na tela (padrão `100`).
     * @param y Coordenada Y inicial na tela (padrão `100`).
     * @param width Largura inicial da janela em pixels (padrão `360`).
     * @param height Altura inicial da janela em pixels (padrão `300`).
     */
    Window(const std::wstring& title, int x = 100, int y = 100, int width = 360, int height = 300);

    /**
     * @brief Constrói uma janela principal com título em `std::string` (UTF-8 ou ANSI).
     * @param title Título exibido na barra da janela.
     * @param x Coordenada X inicial na tela (padrão `100`).
     * @param y Coordenada Y inicial na tela (padrão `100`).
     * @param width Largura inicial da janela em pixels (padrão `360`).
     * @param height Altura inicial da janela em pixels (padrão `300`).
     */
    Window(const std::string& title, int x = 100, int y = 100, int width = 360, int height = 300);

    /**
     * @brief Atualiza o título da janela usando `std::wstring`.
     * @param title Novo título da janela.
     */
    void setTitle(const std::wstring& title);

    /**
     * @brief Atualiza o título da janela usando `std::string` (UTF-8 ou ANSI).
     * @param title Novo título da janela.
     */
    void setTitle(const std::string& title);

    /** @brief Maximiza a janela (`ShowWindow(m_hwnd, SW_MAXIMIZE)`). */
    void maximize();

    /** @brief Minimiza a janela (`ShowWindow(m_hwnd, SW_MINIMIZE)`). */
    void minimize();

    /**
     * @brief Finaliza o modo de construção, cria o `HWND` (se necessário), exibe a janela e foca o primeiro controle.
     */
    void show();

    /**
     * @brief Executa o loop principal de eventos Win32 até o fechamento da janela.
     * @details Utiliza `IsDialogMessage()` para habilitar navegação por `Tab` entre controles filhos.
     */
    void runEventLoop();

    /**
     * @brief Redimensiona a janela externa somando altura útil dos componentes, bordas e barra de título (`AdjustWindowRectEx`).
     */
    void adjustToContent() override;

    /**
     * @brief Cria a janela top-level Win32, aplica DWM, cria os controles filhos e chama adjustToContent().
     * @param parentHwnd Geralmente `NULL` para janelas principais.
     * @param id Identificador (tipicamente `0` para janelas principais).
     */
    void create(HWND parentHwnd, int id) override;
};

/**
 * @ingroup oosui_controls
 * @brief Botão clicável com renderização customizada via GDI+ (`BS_OWNERDRAW`).
 *
 * @details
 * Possui altura padrão de `35` pixels e cor de fundo inicial `RGB(225, 225, 225)`.
 * Quando pressionado (`ODS_SELECTED`), é desenhado em `RGB(180, 180, 180)`;
 * quando focado (`ODS_FOCUS`), exibe borda azul `RGB(0, 120, 215)` de `2.0f` px.
 */
class Button : public Component {
public:
    /**
     * @brief Tipo do callback disparado ao clicar no botão.
     * @param sender Referência para o componente (`Button`) clicado.
     * @param userData Ponteiro arbitrário fornecido em setCallback().
     */
    using ClickCallback = void(*)(Component& sender, void* userData);

private:
    ClickCallback m_callback = nullptr; ///< Ponteiro para a função callback registrada pelo usuário.
    void* m_userData = nullptr;         ///< Ponteiro de contexto repassado ao callback no clique.

public:
    /**
     * @brief Constrói um botão com rótulo em `std::wstring`.
     * @param label Texto do botão.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `35`).
     */
    Button(const std::wstring& label, int x = 0, int y = 0, int width = 0, int height = 35);

    /**
     * @brief Constrói um botão com rótulo em `std::string` (UTF-8 ou ANSI).
     * @param label Texto do botão.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `35`).
     */
    Button(const std::string& label, int x = 0, int y = 0, int width = 0, int height = 35);

    /**
     * @brief Atualiza o texto exibido no botão (`std::wstring`).
     * @param label Novo texto do botão.
     */
    void setLabel(const std::wstring& label);

    /**
     * @brief Atualiza o texto exibido no botão (`std::string`).
     * @param label Novo texto do botão (UTF-8 ou ANSI).
     */
    void setLabel(const std::string& label);

    /**
     * @brief Registra a função callback executada quando o botão é clicado.
     * @param cb Ponteiro de função @ref ClickCallback.
     * @param userData Ponteiro de contexto do usuário repassado ao callback.
     */
    void setCallback(ClickCallback cb, void* userData);

    /**
     * @brief Invoca o callback registrado caso `m_callback` seja não nulo.
     */
    void triggerClick() override;

    /**
     * @brief Cria o controle Win32 `BUTTON` com estilos `WS_VISIBLE | WS_CHILD | BS_OWNERDRAW | WS_TABSTOP`.
     * @param parentHwnd Handle do painel/janela pai.
     * @param id Identificador do controle filho.
     */
    void create(HWND parentHwnd, int id) override;

    /**
     * @brief Desenha o botão via GDI+ (fundo, borda de foco e texto centralizado com atalho `&`).
     * @param dis Estrutura `DRAWITEMSTRUCT` recebida em `WM_DRAWITEM`.
     */
    void draw(LPDRAWITEMSTRUCT dis) override;
};

/**
 * @ingroup oosui_controls
 * @brief Rótulo de texto estático com desenho GDI+ ClearType e suporte a transparência (`SS_OWNERDRAW`).
 *
 * @details
 * Altura padrão de `25` pixels, alinhamento horizontal configurável e modo transparente
 * ativado por padrão (`DrawThemeParentBackground`).
 */
class Label : public Component {
protected:
    Gdiplus::StringAlignment m_align = Gdiplus::StringAlignmentNear; ///< Alinhamento horizontal do texto (padrão `StringAlignmentNear`).
    bool m_transparent = true;                                       ///< Se `true`, preserva o fundo do componente pai ao desenhar.
    HFONT m_hFont = nullptr;                                         ///< Handle `HFONT` associado ao rótulo (liberado no destrutor).

    /**
     * @brief Recria `m_hFont` de acordo com `m_fontFamily`, `m_fontSize`, `m_fontStyle` e DPI da tela.
     */
    void updateFont() override;

public:
    /**
     * @brief Constrói um rótulo com texto em `std::wstring`.
     * @param text Texto inicial do rótulo.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `25`).
     */
    Label(const std::wstring& text, int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Constrói um rótulo com texto em `std::string` (UTF-8 ou ANSI).
     * @param text Texto inicial do rótulo.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `25`).
     */
    Label(const std::string& text, int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Destrutor virtual; libera `m_hFont` caso tenha sido criado.
     */
    virtual ~Label();

    /**
     * @brief Altera o texto exibido pelo rótulo (`std::wstring`) e solicita redesenho.
     * @param text Novo texto.
     */
    void setText(const std::wstring& text);

    /**
     * @brief Altera o texto exibido pelo rótulo (`std::string`) e solicita redesenho.
     * @param text Novo texto (UTF-8 ou ANSI).
     */
    void setText(const std::string& text);

    /**
     * @brief Define o alinhamento horizontal do texto (`Near`, `Center` ou `Far`).
     * @param align Valor da enumeração `Gdiplus::StringAlignment`.
     */
    void setAlignment(Gdiplus::StringAlignment align);

    /**
     * @brief Habilita ou desabilita o fundo transparente do rótulo.
     * @param transparent `true` para fundo transparente; `false` para preencher com `m_bgColor`.
     */
    void setTransparent(bool transparent);

    /**
     * @brief Cria o controle Win32 `STATIC` com `SS_OWNERDRAW | SS_NOTIFY`.
     * @param parentHwnd Handle do painel/janela pai.
     * @param id Identificador do controle filho.
     */
    void create(HWND parentHwnd, int id) override;

    /**
     * @brief Renderiza o fundo (transparente ou sólido) e o texto via GDI+ com `TextRenderingHintClearTypeGridFit`.
     * @param dis Estrutura `DRAWITEMSTRUCT` recebida em `WM_DRAWITEM`.
     */
    void draw(LPDRAWITEMSTRUCT dis) override;
};

/**
 * @ingroup oosui_controls
 * @brief Rótulo com hiperlink clicável baseado no controle nativo `SysLink` do Windows.
 *
 * @details
 * Aceita tags HTML `<a href="...">texto</a>` no texto do rótulo. Quando o usuário
 * clica ou pressiona `Enter` com o foco no link, `Panel::WndProc` intercepta `WM_NOTIFY`
 * (`NM_CLICK` / `NM_RETURN`) e abre `pNMLink->item.szUrl` via `ShellExecuteW`.
 */
class LinkLabel : public Label {
public:
    /**
     * @brief Constrói um `LinkLabel` com marcação de texto em `std::wstring`.
     * @param text Texto contendo marcação `<a href="...">...</a>`.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `25`).
     */
    LinkLabel(const std::wstring& text, int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Constrói um `LinkLabel` com marcação de texto em `std::string` (UTF-8 ou ANSI).
     * @param text Texto contendo marcação `<a href="...">...</a>`.
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura em pixels (padrão `25`).
     */
    LinkLabel(const std::string& text, int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Cria o controle nativo `SysLink` (`WS_VISIBLE | WS_CHILD | WS_TABSTOP | LWS_TRANSPARENT`).
     * @param parentHwnd Handle do painel/janela pai.
     * @param id Identificador do controle filho.
     */
    void create(HWND parentHwnd, int id) override;

    /**
     * @brief Implementação vazia, pois o controle `SysLink` realiza sua própria renderização nativa.
     * @param dis Estrutura `DRAWITEMSTRUCT` (não utilizada).
     */
    void draw(LPDRAWITEMSTRUCT dis) override;
};

/**
 * @ingroup oosui_controls
 * @brief Campo de entrada de texto composto por um rótulo opcional (`STATIC`) e uma caixa `EDIT`.
 *
 * @details
 * A altura total do componente (`m_height`) é mantida automaticamente como `m_editHeight + m_labelHeight`,
 * onde `m_labelHeight` depende da existência de texto em `m_label` e da altura em pixels da fonte atual.
 */
class Input : public Component {
protected:
    std::wstring m_label;                        ///< Texto do rótulo exibido acima da caixa de edição.
    HWND m_labelHwnd = nullptr;                  ///< Handle `HWND` do controle `STATIC` do rótulo (`nullptr` se vazio/não criado).

    COLORREF m_labelTextColor = RGB(0, 0, 0);    ///< Cor do texto do rótulo.
    COLORREF m_editBgColor = RGB(255, 255, 255); ///< Cor de fundo da caixa de edição `EDIT` (padrão branco).
    HBRUSH m_editBgBrush = nullptr;              ///< Pincel sólido Win32 da caixa de edição.

    HFONT m_hFont = nullptr;                     ///< Fonte compartilhada entre o rótulo e a caixa `EDIT`.
    int m_labelHeight = 0;                       ///< Altura reservada ao rótulo em pixels (`0` se `m_label` estiver vazio).
    int m_editHeight = 0;                        ///< Altura da caixa de edição em pixels (definida pelo parâmetro `height` do construtor).

    /**
     * @brief Recria `m_hFont` conforme DPI, recalcula `m_labelHeight` e `m_height` e atualiza os controles.
     */
    void updateFont() override;

public:
    /**
     * @brief Constrói um campo de entrada com strings Unicode (`std::wstring`).
     * @param label Texto do rótulo superior (se vazio, não cria `STATIC`).
     * @param initialText Texto inicial da caixa de edição (padrão `L""`).
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura da caixa de edição em pixels (padrão `25`).
     */
    Input(const std::wstring& label, const std::wstring& initialText = L"", int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Constrói um campo de entrada com strings `std::string` (UTF-8 ou ANSI).
     * @param label Texto do rótulo superior.
     * @param initialText Texto inicial da caixa de edição (padrão `""`).
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura da caixa de edição em pixels (padrão `25`).
     */
    Input(const std::string& label, const std::string& initialText = "", int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Destrutor virtual; libera `m_hFont` e `m_editBgBrush`.
     */
    virtual ~Input();

    /**
     * @brief Verifica se `hwnd` corresponde à caixa de edição (`m_hwnd`) ou ao rótulo (`m_labelHwnd`).
     * @param hwnd Handle Win32 consultado.
     * @return `true` se pertencer ao campo de entrada; `false` caso contrário.
     */
    bool handlesHWND(HWND hwnd) const override;

    /**
     * @brief Define a cor de fundo da caixa de edição quando `explicitOverride` é `true` e invalida os controles.
     * @param color Nova cor `COLORREF`.
     * @param explicitOverride Se `true`, altera `m_editBgColor` e marca `m_hasCustomBgColor`.
     */
    void setBgColor(COLORREF color, bool explicitOverride = true) override;

    /**
     * @brief Define a cor do texto do rótulo (sempre) e da caixa de edição (quando `explicitOverride` é `true`).
     * @param color Nova cor `COLORREF`.
     * @param explicitOverride Se `true`, altera `m_textColor` e marca `m_hasCustomTextColor`.
     */
    void setTextColor(COLORREF color, bool explicitOverride = true) override;

    /**
     * @brief Configura cores distintas para `m_labelHwnd` (fundo transparente do pai) e `m_hwnd` (`m_editBgBrush`).
     * @param hdc Contexto de dispositivo do controle.
     * @param hCtl Handle do controle (`m_labelHwnd` ou `m_hwnd`).
     * @param msg Mensagem Win32 (`WM_CTLCOLORSTATIC` ou `WM_CTLCOLOREDIT`).
     * @param parentBrush Pincel de fundo do painel pai.
     * @return Pincel `HBRUSH` apropriado ao subcontrole.
     */
    HBRUSH onCtlColor(HDC hdc, HWND hCtl, UINT msg, HBRUSH parentBrush) override;

    /**
     * @brief Atualiza o texto do rótulo (`std::wstring`).
     * @param label Novo texto do rótulo.
     */
    void setLabel(const std::wstring& label);

    /**
     * @brief Atualiza o texto do rótulo (`std::string`).
     * @param label Novo texto do rótulo (UTF-8 ou ANSI).
     */
    void setLabel(const std::string& label);

    /**
     * @brief Define o texto atual da caixa de edição (`std::wstring`).
     * @param text Novo texto do campo.
     */
    void setText(const std::wstring& text);

    /**
     * @brief Define o texto atual da caixa de edição (`std::string`).
     * @param text Novo texto do campo (UTF-8 ou ANSI).
     */
    void setText(const std::string& text);

    /**
     * @brief Obtém o texto atual da caixa de edição em `std::wstring` (lendo do `HWND` se já criado).
     * @return Conteúdo atual em UTF-16.
     */
    std::wstring getTextW() const;

    /**
     * @brief Obtém o texto atual da caixa de edição convertido para `std::string` em UTF-8.
     * @return Conteúdo atual em UTF-8.
     */
    std::string getText() const;

    /**
     * @brief Reposiciona tanto o rótulo superior quanto a caixa de edição logo abaixo dele.
     * @param x Nova coordenada X em pixels.
     * @param y Nova coordenada Y em pixels.
     */
    void setPosition(int x, int y) override;

    /**
     * @brief Redimensiona o rótulo (`m_labelHeight`) e a caixa de edição (`m_height - m_labelHeight`).
     * @param width Nova largura em pixels.
     * @param height Nova altura total em pixels.
     */
    void setSize(int width, int height) override;

    /**
     * @brief Cria os controles Win32 `STATIC` (se `m_label` não for vazio) e `EDIT` (`WS_EX_CLIENTEDGE`).
     * @param parentHwnd Handle do painel/janela pai.
     * @param id Identificador numérico do controle `EDIT`.
     */
    void create(HWND parentHwnd, int id) override;
};

/**
 * @ingroup oosui_controls
 * @brief Campo de saída de dados não editável derivado de @ref Input.
 *
 * @details
 * Cria os mesmos controles visuais de `Input`, porém envia `EM_SETREADONLY` com `TRUE`
 * logo após a criação, impedindo edição direta pelo usuário enquanto mantém seleção e cópia.
 */
class Output : public Input {
public:
    /**
     * @brief Constrói um campo de saída somente leitura com strings Unicode (`std::wstring`).
     * @param label Rótulo exibido acima do campo.
     * @param initialText Texto inicial (padrão `L""`).
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura da caixa de exibição em pixels (padrão `25`).
     */
    Output(const std::wstring& label, const std::wstring& initialText = L"", int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Constrói um campo de saída somente leitura com strings `std::string` (UTF-8 ou ANSI).
     * @param label Rótulo exibido acima do campo.
     * @param initialText Texto inicial (padrão `""`).
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `0`).
     * @param height Altura da caixa de exibição em pixels (padrão `25`).
     */
    Output(const std::string& label, const std::string& initialText = "", int x = 0, int y = 0, int width = 0, int height = 25);

    /**
     * @brief Cria o controle via Input::create() e aplica `EM_SETREADONLY` como `TRUE`.
     * @param parentHwnd Handle do painel/janela pai.
     * @param id Identificador do controle filho.
     */
    void create(HWND parentHwnd, int id) override;

    /**
     * @brief Alterna dinamicamente o modo somente leitura do controle após sua criação.
     * @param readOnly `true` para bloquear edição; `false` para permitir edição.
     */
    void setReadOnly(bool readOnly);
};

/**
 * @ingroup oosui_layouts
 * @brief Gerenciador de layout que empilha os componentes de um painel verticalmente.
 *
 * @details
 * Posiciona cada filho sequencialmente de cima para baixo respeitando as margens
 * (`m_marginTop`, `m_marginBottom`, `m_marginLeft`, `m_marginRight`) e o espaçamento
 * vertical (`m_spacing`). Quando `m_autoWidth` é `true`, ajusta a largura de cada
 * componente à largura disponível do painel.
 */
class VerticalLayout : public Layout {
private:
    int m_spacing = 5;       ///< Espaçamento vertical entre componentes adjacentes em pixels (padrão `5`).
    int m_marginTop = 10;    ///< Margem superior interna do painel em pixels (padrão `10`).
    int m_marginBottom = 10; ///< Margem inferior interna do painel em pixels (padrão `10`).
    int m_marginLeft = 10;   ///< Margem esquerda interna do painel em pixels (padrão `10`).
    int m_marginRight = 10;  ///< Margem direita interna do painel em pixels (padrão `10`).
    bool m_autoWidth = true; ///< Indica se os componentes devem expandir para preencher a largura útil.

public:
    /**
     * @brief Constrói um layout vertical com espaçamento e margem uniforme nos quatro lados.
     * @param spacing Espaço vertical entre componentes em pixels (padrão `5`).
     * @param margin Margem aplicada a todos os lados em pixels (padrão `10`).
     */
    VerticalLayout(int spacing = 5, int margin = 10);

    /**
     * @brief Constrói um layout vertical com margens individuais para cada lado.
     * @param spacing Espaço vertical entre componentes em pixels.
     * @param top Margem superior em pixels.
     * @param bottom Margem inferior em pixels.
     * @param left Margem esquerda em pixels.
     * @param right Margem direita em pixels.
     */
    VerticalLayout(int spacing, int top, int bottom, int left, int right);

    /** @brief Define o espaçamento vertical entre componentes. @param spacing Valor em pixels. */
    void setSpacing(int spacing);

    /** @brief Retorna o espaçamento vertical atual. @return Valor em pixels. */
    int getSpacing() const;

    /** @brief Define uma margem uniforme nos quatro lados do painel. @param margin Valor em pixels. */
    void setMargin(int margin);

    /**
     * @brief Define margens individuais nos quatro lados do painel.
     * @param top Margem superior em pixels.
     * @param bottom Margem inferior em pixels.
     * @param left Margem esquerda em pixels.
     * @param right Margem direita em pixels.
     */
    void setMargins(int top, int bottom, int left, int right);

    /** @brief Ativa ou desativa o ajuste automático de largura dos filhos. @param autoWidth Estado desejado. */
    void setAutoWidth(bool autoWidth);

    /** @brief Verifica se o ajuste automático de largura está ativo. @return `true` se ativo. */
    bool isAutoWidth() const;

    /**
     * @brief Recalcula posição e largura/altura de cada componente presente em `panel`.
     * @param panel Ponteiro para o painel alvo (ignorado se `nullptr`).
     */
    void update(Panel* panel) override;
};

/**
 * @ingroup oosui_controls
 * @brief Componente de tabela tabular baseado no controle `WC_LISTVIEWW` (`LVS_REPORT`).
 *
 * @details
 * Mantém o modelo lógico em memória (`m_colHeaders`, `m_rowHeaders`, `m_data`) e o
 * sincroniza com o ListView Win32 (com estilos estendidos `LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT`).
 *
 * A coluna `0` do controle Win32 (largura `40` px) é reservada ao cabeçalho das linhas;
 * as colunas de dados do usuário (`0..getColumnCount()-1`) ocupam os índices `1..N`
 * (largura inicial `100` px). Inclui também um sistema de cursor lógico (`m_cursorRow`,
 * `m_cursorCol`) para preenchimento ou navegação sequencial em grade.
 */
class Table : public Component {
protected:
    HFONT m_hFont = nullptr;                        ///< Handle `HFONT` opcional aplicado ao ListView na criação.
    int m_rows = 0;                                 ///< Quantidade atual de linhas na tabela.
    int m_cols = 0;                                 ///< Quantidade atual de colunas de dados na tabela.

    int m_cursorRow = 0;                            ///< Índice da linha atual do cursor lógico.
    int m_cursorCol = 0;                            ///< Índice da coluna atual do cursor lógico.

    std::vector<std::wstring> m_colHeaders;         ///< Títulos dos cabeçalhos das colunas de dados.
    std::vector<std::wstring> m_rowHeaders;         ///< Rótulos dos cabeçalhos das linhas (exibidos na coluna 0).
    std::vector<std::vector<std::wstring>> m_data;  ///< Matriz bidimensional (`m_rows` x `m_cols`) com os textos das células.

    /**
     * @brief Converte um índice de coluna baseado em zero para letras estilo planilha (`0 -> A`, `25 -> Z`, `26 -> AA`).
     * @param index Índice da coluna (`>= 0`).
     * @return Identificador alfabético correspondente em `std::wstring`.
     */
    std::wstring indexToLetter(int index) const;

    /**
     * @brief Insere a coluna `colIndex` no controle ListView (`m_hwnd`) e preenche suas células existentes.
     * @param colIndex Índice lógico da coluna (`0..m_cols-1`).
     */
    void syncColumnToView(int colIndex);

    /**
     * @brief Insere a linha `rowIndex` no controle ListView (`m_hwnd`) com seu cabeçalho e células.
     * @param rowIndex Índice lógico da linha (`0..m_rows-1`).
     */
    void syncRowToView(int rowIndex);

public:
    /**
     * @brief Constrói uma tabela vazia com dimensões padrão (`300x200`).
     * @param x Coordenada X em pixels (padrão `0`).
     * @param y Coordenada Y em pixels (padrão `0`).
     * @param width Largura em pixels (padrão `300`).
     * @param height Altura em pixels (padrão `200`).
     */
    Table(int x = 0, int y = 0, int width = 300, int height = 200);

    /** @brief Destrutor virtual padrão. */
    virtual ~Table() = default;

    /** @name Gerenciamento de Colunas
     * @{
     */

    /**
     * @brief Adiciona uma nova coluna ao final da tabela (`std::wstring`).
     * @param header Título da coluna. Se vazio (`L""`), gera letra automática via indexToLetter().
     */
    void addColumn(const std::wstring& header = L"");

    /**
     * @brief Adiciona uma nova coluna ao final da tabela (`std::string`).
     * @param header Título da coluna (UTF-8 ou ANSI). Se vazio (`""`), gera letra automática.
     */
    void addColumn(const std::string& header = "");

    /**
     * @brief Remove a coluna especificada pelo índice lógico (`0..m_cols-1`).
     * @param index Índice da coluna a remover (ignorado se fora do intervalo).
     */
    void removeColumn(int index);

    /** @} */

    /** @name Gerenciamento de Linhas
     * @{
     */

    /**
     * @brief Adiciona uma nova linha vazia ao final da tabela (`std::wstring`).
     * @param header Rótulo do cabeçalho da linha. Se vazio (`L""`), utiliza numeração `"1"`, `"2"`, etc.
     */
    void addRow(const std::wstring& header = L"");

    /**
     * @brief Adiciona uma nova linha vazia ao final da tabela (`std::string`).
     * @param header Rótulo do cabeçalho da linha (UTF-8 ou ANSI). Se vazio, numera automaticamente.
     */
    void addRow(const std::string& header = "");

    /**
     * @brief Remove a linha especificada pelo índice lógico (`0..m_rows-1`).
     * @param index Índice da linha a remover (ignorado se fora do intervalo).
     */
    void removeRow(int index);

    /** @} */

    /** @name Acesso aos Dados das Células
     * @{
     */

    /**
     * @brief Define o conteúdo textual de uma célula (`std::wstring`).
     * @param row Índice da linha (`0..m_rows-1`).
     * @param col Índice da coluna (`0..m_cols-1`).
     * @param text Novo texto da célula (ignorado se `row` ou `col` estiverem fora do intervalo).
     */
    void setCellText(int row, int col, const std::wstring& text);

    /**
     * @brief Define o conteúdo textual de uma célula (`std::string`).
     * @param row Índice da linha (`0..m_rows-1`).
     * @param col Índice da coluna (`0..m_cols-1`).
     * @param text Novo texto da célula (UTF-8 ou ANSI).
     */
    void setCellText(int row, int col, const std::string& text);

    /**
     * @brief Obtém o texto armazenado em uma célula como `std::wstring`.
     * @param row Índice da linha.
     * @param col Índice da coluna.
     * @return Texto da célula, ou `L""` se `row` ou `col` estiverem fora dos limites.
     */
    std::wstring getCellTextW(int row, int col) const;

    /**
     * @brief Obtém o texto armazenado em uma célula convertido para `std::string` (UTF-8).
     * @param row Índice da linha.
     * @param col Índice da coluna.
     * @return Texto da célula em UTF-8, ou `""` se `row` ou `col` estiverem fora dos limites.
     */
    std::string getCellText(int row, int col) const;

    /** @} */

    /** @name Customização de Cabeçalhos
     * @{
     */

    /**
     * @brief Altera o título do cabeçalho de uma coluna existente (`std::wstring`).
     * @param col Índice da coluna (`0..m_cols-1`).
     * @param text Novo texto do cabeçalho.
     */
    void setColumnHeader(int col, const std::wstring& text);

    /**
     * @brief Altera o título do cabeçalho de uma coluna existente (`std::string`).
     * @param col Índice da coluna (`0..m_cols-1`).
     * @param text Novo texto do cabeçalho (UTF-8 ou ANSI).
     */
    void setColumnHeader(int col, const std::string& text);

    /**
     * @brief Altera o rótulo do cabeçalho de uma linha existente (`std::wstring`).
     * @param row Índice da linha (`0..m_rows-1`).
     * @param text Novo texto do cabeçalho da linha.
     */
    void setRowHeader(int row, const std::wstring& text);

    /**
     * @brief Altera o rótulo do cabeçalho de uma linha existente (`std::string`).
     * @param row Índice da linha (`0..m_rows-1`).
     * @param text Novo texto do cabeçalho da linha (UTF-8 ou ANSI).
     */
    void setRowHeader(int row, const std::string& text);

    /** @} */

    /** @name Consultas de Tamanho
     * @{
     */

    /** @brief Retorna o número atual de linhas da tabela. @return Quantidade de linhas. */
    int getRowCount() const;

    /** @brief Retorna o número atual de colunas de dados da tabela. @return Quantidade de colunas. */
    int getColumnCount() const;

    /** @} */

    /** @name Seleção Visual
     * @{
     */

    /**
     * @brief Seleciona visualmente uma linha no ListView, move o foco para ela e rola para mantê-la visível.
     * @param row Índice da linha (`0..m_rows-1`).
     */
    void selectRow(int row);

    /** @} */

    /** @name Navegação via Cursor Lógico
     * @{
     */

    /** @brief Retorna o índice da linha atual do cursor lógico. @return Linha atual. */
    int getCursorRow() const;

    /** @brief Retorna o índice da coluna atual do cursor lógico. @return Coluna atual. */
    int getCursorCol() const;

    /**
     * @brief Posiciona o cursor lógico diretamente nas coordenadas `(row, col)`.
     * @param row Índice da linha desejada.
     * @param col Índice da coluna desejada.
     */
    void setCursor(int row, int col);

    /**
     * @brief Desloca o cursor lógico realizando quebra automática de linha ao ultrapassar as colunas.
     * @details Se `m_cursorCol` ultrapassar `m_cols - 1` ou ficar negativo (com `m_cols > 0`),
     *          ajusta `m_cursorRow` correspondentemente e limita `m_cursorRow >= 0`.
     * @param dRow Deslocamento relativo de linhas (padrão `0`).
     * @param dCol Deslocamento relativo de colunas (padrão `1`).
     */
    void moveCursor(int dRow = 0, int dCol = 1);

    /**
     * @brief Verifica se o cursor lógico ultrapassou a última linha da tabela (`m_cursorRow >= m_rows`).
     * @return `true` se `m_cursorRow >= m_rows`; `false` caso contrário.
     */
    bool isCursorAtEnd() const;

    /** @} */

    /**
     * @brief Cria o controle Win32 `WC_LISTVIEWW`, configura grade/seleção e sincroniza colunas e linhas existentes.
     * @param parentHwnd Handle do painel/janela pai.
     * @param id Identificador do controle filho.
     */
    void create(HWND parentHwnd, int id) override;
};

} // namespace oosui

#endif // OOSUI_HPP
