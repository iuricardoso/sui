# Compilação, Vinculação e Empacotamento {#building}

@tableofcontents

Esta página documenta todos os requisitos de compilação, arquivos de projeto, recursos do Windows e scripts de instalação incluídos no repositório da SUI v0.5.

---

## Requisitos de Plataforma e Bibliotecas Win32 {#build_requirements}

A SUI foi desenvolvida exclusivamente para **Microsoft Windows** (Win32 API com `UNICODE` habilitado por padrão em `oosui.hpp`).

As seguintes bibliotecas do sistema Windows são necessárias durante a vinculação (*linking*):

| Biblioteca | Uso na SUI |
|---|---|
| `gdiplus` | Desenho anti-aliased de `Button` e `Label` (`Gdiplus::Graphics`, `GDIPlusManager`). |
| `dwmapi` | Efeito visual da janela via `DwmEnableBlurBehindWindow()` em `Window::applyDWM()`. |
| `uxtheme` | Renderização de fundo transparente do tema pai em `Label::draw()` via `DrawThemeParentBackground()`. |
| `comctl32` | Inicialização e uso de controles comuns `SysLink` (`LinkLabel`) e `WC_LISTVIEWW` (`Table`). |
| `shell32` | Abertura de URLs externas em `LinkLabel` via `ShellExecuteW()`. |
| `gdi32` | Criação/exclusão de fontes (`CreateFontW`), pincéis (`CreateSolidBrush`) e consulta de DPI (`GetDeviceCaps(..., LOGPIXELSY)`). |
| `user32` | Criação de janelas/controles (`CreateWindowExW`), loop de mensagens, `MessageBoxW`, `IsDialogMessage`, etc. |
| `kernel32` | `GetModuleHandle`, conversões `MultiByteToWideChar` / `WideCharToMultiByte`. |

> **No MSVC (`_MSC_VER`):** o cabeçalho `oosui.hpp` já inclui diretivas `#pragma comment(lib, ...)` para `gdiplus.lib`, `dwmapi.lib`, `user32.lib`, `gdi32.lib`, `uxtheme.lib`, `comctl32.lib` e `shell32.lib`.

---

## Compilação via Linha de Comando (MinGW / GCC) {#build_mingw}

Como `sui.cpp` e `oosui.cpp` são implementados em C++, a etapa de vinculação deve ser feita com `g++` (mesmo quando a aplicação do usuário estiver em C, como `basic.c`).

### Compilando um programa em C (`basic.c`)

```bat
gcc -Wall -c src/samples/basic.c -Isrc/libsui/include -o basic.o
g++ -Wall -c src/libsui/src/sui.cpp -Isrc/libsui/include -o sui.o
g++ -Wall -c src/libsui/src/oosui.cpp -Isrc/libsui/include -o oosui.o
g++ basic.o sui.o oosui.o -o basic.exe -lgdiplus -ldwmapi -lgdi32 -luser32 -luxtheme -lcomctl32 -lshell32
```

### Compilando um programa em C++ (`table.cpp`)

```bat
g++ -Wall -c src/samples/table.cpp -Isrc/libsui/include -o table.o
g++ -Wall -c src/libsui/src/oosui.cpp -Isrc/libsui/include -o oosui.o
g++ table.o oosui.o -o table.exe -lgdiplus -ldwmapi -lgdi32 -luser32 -luxtheme -lcomctl32 -lshell32
```

*(Dica: adicione `-mwindows` na vinculação final se desejar ocultar a janela de console em aplicativos GUI.)*

---

## Projeto Code::Blocks (`src/SUI-v0.5.cbp`) {#build_codeblocks}

O repositório inclui o arquivo de projeto `src/SUI-v0.5.cbp` (e `src/SUI-v0.5.layout`) configurado para o compilador GCC/MinGW:

- **Diretório de inclusão**: `libsui/include`
- **Opções do compilador**: `-Wall` (`-g` em Debug; `-O2` em Release)
- **Opções/Bibliotecas de link**: `-lgdiplus -ldwmapi -lgdi32 -luser32 -luxtheme` + bibliotecas `gdi32`, `user32`, `kernel32`, `comctl32` (e `-s` em Release).
- **Unidades incluídas**:
  - `libsui/include/sui.h`
  - `libsui/include/oosui.hpp`
  - `libsui/src/sui.cpp`
  - `libsui/src/oosui.cpp`
  - `samples/table.cpp`
  - `app.manifest.xml` e `app.rc` (compilados com `WINDRES`)

---

## Manifesto de Controles Comuns (`src/app.manifest.xml` e `src/app.rc`) {#build_manifest}

Para que os controles modernos do Windows (`SysLink` em `LinkLabel` e `WC_LISTVIEWW` v6 em `Table`, além do visual temático padrão) funcionem corretamente com a versão 6 da `ComCtl32.dll`, o projeto inclui:

- **`src/app.rc`**: declara o recurso de manifesto `1 24 "app.manifest.xml"`.
- **`src/app.manifest.xml`**: solicita dependência explícita para `Microsoft.Windows.Common-Controls` versão `6.0.0.0` (`publicKeyToken="6595b64144ccf1df"`).

Para compilar o arquivo de recursos no MinGW, utilize `windres`:

```bat
windres src/app.rc -O coff -o app.res
```

E inclua `app.res` no comando de vinculação do `g++`.

---

## Empacotamento com Inno Setup (`inosetup/sui_setup.iss`) {#build_installer}

O script `inosetup/sui_setup.iss` gera o instalador `suisetup.exe` para distribuir a SUI v0.5 como **modelo de projeto (UserTemplate) do Code::Blocks**:

- **Nome / Versão**: `Simplex User Interface` `0.5`
- **Destino de instalação**: `{userappdata}\CodeBlocks\UserTemplates\SUI-v0.5` (instalação por usuário, `PrivilegesRequired=lowest`, sem desinstalador)
- **Idiomas do instalador**: Inglês (`english`) e Português Brasileiro (`brazilianportuguese`)
- **Arquivos empacotados**: `app.manifest.xml`, `app.rc`, `main.c`, `oosui.cpp`, `oosui.hpp`, `sui.cpp`, `sui.h`, `SUI-v0.5.cbp` e `SUI-v0.5.layout`.
