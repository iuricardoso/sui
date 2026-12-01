# Biblioteca SUI — Simplex User Interface (v0.5) {#mainpage}

@tableofcontents

## Visão Geral {#overview}

A **SUI (Simplex User Interface)** é uma biblioteca nativa de interface gráfica de usuário (GUI) para **Windows**, projetada para permitir a criação rápida e direta de janelas, formulários, botões, rótulos, hiperlinks e tabelas tanto em **linguagem C** quanto em **C++** — sem dependências externas além das bibliotecas padrão da API Win32.

A biblioteca é organizada em duas camadas complementares:

1. **Camada C Procedural (`sui.h` / `sui.cpp`)**: expõe uma API minimalista e opaca (`::SUI`) inspirada nas funções clássicas da biblioteca padrão `stdio.h` (`sui_scanf()`, `sui_printf()`), ideal para programas em C puro e ensino de programação.
2. **Camada C++ Orientada a Objetos (`oosui.hpp` / `oosui.cpp` — *Object-Oriented SUI*)**: implementa toda a fundação gráfica sobre a API Win32, GDI+, DWM, UxTheme e Common Controls v6 dentro do namespace `oosui`, com construção automática de hierarquia via pilha de painéis, gerenciador de layout (`oosui::VerticalLayout`), controles estilizados (`oosui::Button`, `oosui::Label`, `oosui::LinkLabel`, `oosui::Input`, `oosui::Output`, `oosui::Table`) e gerenciamento de ciclo de vida.

---

## Principais Recursos {#features}

- **Dupla interface (C e C++)**: use a API C simplificada via `<sui.h>` ou controle diretamente classes, layouts, fontes e cores via `<oosui.hpp>`.
- **Construção automática de componentes**: na camada C++, componentes instanciados entre a criação de um `oosui::Panel`/`oosui::Window` e `Window::show()` (ou `Panel::endBuilding()`) são registrados automaticamente no painel ativo no topo da pilha.
- **Layout vertical automático**: `oosui::VerticalLayout` posiciona e dimensiona os componentes verticalmente com espaçamento, margens configuráveis e ajuste automático de largura (`autoWidth`).
- **Herança de estilo em cascata**: cores de fundo (`setBgColor`), cores de texto (`setTextColor`) e fontes (`setFont`) aplicadas a um `oosui::Panel` ou `oosui::Window` propagam automaticamente aos componentes filhos que não possuem sobrescrita explícita.
- **Renderização moderna no Windows**:
  - Inicialização automática de **GDI+** e **Common Controls** (`ICC_LINK_CLASS | ICC_LISTVIEW_CLASSES`) via `oosui::GDIPlusManager`.
  - Botões *owner-drawn* (`BS_OWNERDRAW`) com desenho anti-aliased em GDI+ e borda de foco azul estilo Windows.
  - Rótulos (`STATIC` com `SS_OWNERDRAW`) com suporte a fundo transparente (`DrawThemeParentBackground`) e ClearType.
  - Hiperlinks nativos (`SysLink`) abertos via `ShellExecuteW` ao clicar ou pressionar Enter.
  - Tabelas interativas baseadas em `WC_LISTVIEWW` (`LVS_REPORT`) com cabeçalhos de linha/coluna, seleção de linha e cursor lógico de navegação.
  - Integração com **DWM** (`DwmEnableBlurBehindWindow`).
- **Suporte a Unicode e codificação flexível**: funções utilitárias `oosui::utils::to_wstring()` e `oosui::utils::to_string()` decodificam strings UTF-8 com fallback automático para a página de códigos ANSI do sistema (`CP_ACP`).
- **Navegação por teclado**: loop de eventos com `IsDialogMessage()` habilitando navegação por `Tab` entre controles com `WS_TABSTOP`.

---

## Mapa Completo da Documentação {#doc_map}

| Seção / Página | Conteúdo |
|---|---|
| @subpage architecture | Arquitetura interna, hierarquia de classes, pilha de painéis, fluxo de mensagens Win32, gerenciamento de memória e codificação. |
| @subpage c_api_guide | Guia completo da API procedural em C (`sui.h`), tipos, callbacks, entrada/saída formatada e ciclo de vida. |
| @subpage cpp_api_guide | Guia completo da API orientada a objetos em C++ (`oosui.hpp`), componentes, layouts, estilos e tabelas. |
| @subpage building | Compilação com MinGW/GCC, Code::Blocks (`SUI-v0.5.cbp`), MSVC, manifesto Win32 (`app.manifest.xml`) e instalador (`sui_setup.iss`). |
| @subpage examples_guide | Análise linha a linha dos exemplos oficiais (`basic.c` e `table.cpp`). |
| **Módulos (Topics)** | Agrupamento por funcionalidade: API C, Núcleo OOSUI, Controles, Layouts e Utilitários. |
| **Classes e Arquivos** | Referência exaustiva de todas as classes, structs, funções, métodos e membros internos e públicos. |

---

## Início Rápido {#quickstart}

### Exemplo mínimo em C (`sui.h`)

```c
#include <sui.h>

enum { ID_ENTRADA, ID_BOTAO, ID_SAIDA };

int ao_clicar(SUI ui) {
    float valor = 0.0f;
    sui_scanf(ui, ID_ENTRADA, "%f", &valor);
    sui_printf(ui, ID_SAIDA, "%.2f", valor * 2.0f);
    return 0;
}

int main(void) {
    SUI ui = sui_new("Dobro");
    sui_valueinput(ui, ID_ENTRADA, "Digite um número:");
    sui_button(ui, ID_BOTAO, "Calcular");
    sui_setcallback(ui, ID_BOTAO, ao_clicar);
    sui_valueoutput(ui, ID_SAIDA, "Resultado:");
    sui_show(ui);
    return sui_run(&ui);
}
```

### Exemplo mínimo em C++ (`oosui.hpp`)

```cpp
#include <oosui.hpp>
using namespace oosui;

void aoClicar(Component& sender, void* userData) {
    auto* out = static_cast<Output*>(userData);
    out->setText("Olá, OOSUI!");
}

int main() {
    Window win("Minha Janela OOSUI");
    Output saida("Mensagem:", "");
    Button btn("Dizer Olá");
    btn.setCallback(aoClicar, &saida);

    win.show();
    win.runEventLoop();
    return 0;
}
```
