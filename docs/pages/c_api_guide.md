# Guia Completo da API C (sui.h) {#c_api_guide}

@tableofcontents

A interface em C da biblioteca SUI é declarada em `sui.h` e implementada em `sui.cpp` sobre as classes C++ do namespace `oosui`. Todas as declarações públicas estão protegidas por `extern "C"`, permitindo uso direto tanto em arquivos `.c` quanto `.cpp`.

---

## Tipos Fundamentais {#c_types}

| Tipo | Definição | Descrição |
|---|---|---|
| `::SUI` | `typedef struct SUI_t* SUI;` | Ponteiro opaco que representa uma janela/interface gráfica SUI e mantém o mapa de componentes por ID, contextos de callbacks e estado do último evento. |
| `::sui_callback_t` | `typedef int (*sui_callback_t)(SUI ui);` | Assinatura de função callback associada a um botão. Recebe o handle `SUI` da janela onde o clique ocorreu e retorna `int`. |

---

## Fluxo de Uso em C {#c_workflow}

Um programa típico usando `sui.h` segue cinco etapas:

1. **Definir identificadores inteiros (IDs)** para cada controle (geralmente com `enum`).
2. **Criar a janela** com `sui_new()`.
3. **Adicionar os controles** na ordem vertical desejada usando `sui_valueinput()`, `sui_button()` e `sui_valueoutput()`.
4. **Registrar callbacks** nos botões com `sui_setcallback()`.
5. **Exibir a janela e iniciar o loop de eventos** chamando `sui_show()` seguido de `sui_run(&ui)`.

---

## Referência Funcional Resumida {#c_summary}

### Criação e Ciclo de Vida

- **`sui_new(const char* title)`**: cria uma nova instância `SUI` associada a uma `oosui::Window(title)` com dimensões padrão (`x=100, y=100, width=360, height=300`) e inicializa `last_id = -1` e `last_userdata = nullptr`.
- **`sui_show(SUI ui)`**: finaliza a construção da janela, cria os controles Win32 subjacentes, ajusta a altura da janela ao conteúdo, exibe a janela e foca o primeiro controle.
- **`sui_run(SUI* ui_ptr)`**: executa o loop de eventos Win32 até o fechamento da janela; em seguida libera toda a memória alocada internamente (componentes, contextos de botão, janela e estrutura `SUI_t`), zera `*ui_ptr` (`nullptr`) e retorna `0` (ou `-1` se `ui_ptr` ou `*ui_ptr` forem nulos).

### Controles Disponíveis

- **`sui_valueinput(SUI ui, int id, const char* label)`**: cria um campo de entrada editável (`oosui::Input`) com o rótulo especificado e o associa ao identificador `id`.
- **`sui_valueoutput(SUI ui, int id, const char* label)`**: cria um campo de saída somente leitura (`oosui::Output`) com o rótulo especificado e o associa ao identificador `id`.
- **`sui_button(SUI ui, int id, const char* label)`**: cria um botão clicável (`oosui::Button`) com o texto especificado e o associa ao identificador `id`.

### Leitura e Escrita Formatada (`stdio`-like)

- **`sui_scanf(SUI ui, int id, const char* format, ...)`**: lê o texto atual do componente identificado por `id` (funciona tanto para `Input` quanto para `Output`, pois `Output` herda de `Input`) e aplica `vsscanf()` com a string de formato e os ponteiros passados nos argumentos variádicos. Retorna o número de itens atribuídos com sucesso (ou `0` se `ui` for nulo ou `id` não for um `Input`/`Output`).
- **`sui_printf(SUI ui, int id, const char* format, ...)`**: formata uma string usando `vsnprintf()` (calculando exatamente o tamanho necessário do buffer) e atualiza o texto do componente `Input` ou `Output` identificado por `id` via `setText()`. Retorna a quantidade de caracteres escritos (ou `0` se `ui` for nulo ou `id` não for um `Input`/`Output`).

### Eventos, Callbacks e Alertas

- **`sui_setcallback(SUI ui, int id, sui_callback_t cb)`**: associa a função `cb` ao componente `id` caso ele seja um `oosui::Button`. Internamente, cria um `ButtonContext` que, ao ser acionado pelo clique, atualiza `ui->last_id` e `ui->last_userdata` antes de chamar `cb(ui)`.
- **`sui_get_id(SUI ui)`**: retorna o `id` do último botão cujo callback foi disparado (ou `-1` antes de qualquer disparo ou se `ui` for nulo). Útil quando uma mesma função de callback atende múltiplos botões.
- **`sui_get_userdata(SUI ui)`**: retorna o ponteiro `void*` retido em `last_userdata` do último callback disparado (ou `nullptr` se `ui` for nulo).
- **`sui_alert(SUI ui, const char* format, ...)`**: formata uma mensagem com `vsnprintf()` e exibe uma caixa de diálogo modal (`MessageBoxW` via `oosui::ShowMessage`) com o título fixo `"Alerta"`, vinculada ao `HWND` da janela de `ui` (ou `NULL` se `ui` for nulo).

---

## Observações e Cuidados Importantes {#c_notes}

1. **IDs duplicados**: os componentes são armazenados em `std::map<int, oosui::Component*>`. Reutilizar o mesmo `id` sobrescreve a entrada no mapa (embora o componente anterior continue na `Window`). Utilize um `enum` para garantir IDs únicos.
2. **Ordem de chamada de `sui_setcallback`**: `sui_setcallback(ui, id, cb)` procura `id` em `ui->components[id]`. Portanto, o botão **deve** ter sido criado antes via `sui_button(ui, id, label)`.
3. **Uso de `sui_get_userdata` na v0.5**: na versão atual (`0.5`), a assinatura pública de `sui_setcallback(SUI ui, int id, sui_callback_t cb)` não recebe um parâmetro `void* user_data`, inicializando `ButtonContext::user_data` como `nullptr`. Consequentemente, `sui_get_userdata(ui)` retornará `NULL` até que uma extensão futura permita passar dados de usuário no registro.
4. **Uso de `sui_scanf` com strings**: assim como `sscanf`, formatos como `"%s"` leem até o primeiro espaço em branco; para ler linhas completas com espaços, utilize especificador scanset como `"%[^\n]"`.
5. **Não reutilize `SUI` após `sui_run(&ui)`**: `sui_run` destrói todos os recursos e define `ui = NULL`.
