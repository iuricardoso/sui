/**
 * @file sui.h
 * @brief Interface pública em linguagem C da biblioteca SUI (Simplex User Interface).
 *
 * @details
 * Este cabeçalho declara a API procedural da biblioteca SUI para criação de
 * interfaces gráficas nativas no Windows (Win32) usando apenas funções em C.
 * Todas as declarações são envolvidas em `extern "C"` quando incluídas por
 * compiladores C++, permitindo interoperabilidade direta entre C e C++.
 *
 * Internamente, a implementação em @ref sui.cpp delega cada operação para as
 * classes orientadas a objetos do namespace @ref oosui (definidas em @ref oosui.hpp).
 *
 * @see oosui.hpp
 * @see c_api_guide
 */

#ifndef SUI_H
#define SUI_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup sui_c_api API C (sui.h)
 * @brief Interface procedural simplificada para criação de GUIs em linguagem C.
 * @{
 */

/**
 * @brief Handle opaco que representa uma instância de interface gráfica SUI (janela principal).
 *
 * @details
 * Aponta para a estrutura interna @ref SUI_t, que encapsula a janela (`oosui::Window`),
 * o mapa de componentes indexados por ID, os contextos de callbacks dos botões e
 * o estado retido do último botão acionado.
 *
 * É criado por @ref sui_new e deve ser obrigatoriamente liberado ao término da execução
 * por meio de @ref sui_run.
 */
typedef struct SUI_t* SUI;

/**
 * @brief Tipo de ponteiro de função para callbacks de clique de botão na API C.
 *
 * @param ui Handle da interface gráfica (@ref SUI) que contém o botão clicado.
 *           Dentro do callback, é possível consultar o ID do botão com @ref sui_get_id
 *           e interagir com outros campos usando @ref sui_scanf, @ref sui_printf
 *           e @ref sui_alert.
 * @return Valor inteiro de status retornado pelo callback do usuário (convencionalmente `0`).
 *
 * @see sui_setcallback
 * @see sui_get_id
 * @see sui_get_userdata
 */
typedef int (*sui_callback_t)(SUI ui);

/**
 * @name Criação e Ciclo de Vida
 * @{
 */

/**
 * @brief Cria e inicializa uma nova janela da interface gráfica SUI.
 *
 * @details
 * Aloca dinamicamente uma estrutura @ref SUI_t e cria uma janela `oosui::Window`
 * com o título fornecido e dimensões padrão (`x = 100`, `y = 100`, `width = 360`,
 * `height = 300`). Inicializa `last_id` como `-1` e `last_userdata` como `nullptr`.
 *
 * A janela não é exibida imediatamente; adicione os componentes desejados e
 * chame @ref sui_show seguido de @ref sui_run.
 *
 * @param title Título da janela em string terminada em nulo (UTF-8 ou ANSI do sistema).
 * @return Handle @ref SUI recém-criado para uso nas demais funções da API.
 *
 * @note A memória alocada por esta função é liberada ao encerrar @ref sui_run.
 * @see sui_show
 * @see sui_run
 */
SUI sui_new(const char* title);

/**
 * @brief Exibe a janela SUI na tela e foca o primeiro controle interativo.
 *
 * @details
 * Invoca `oosui::Window::show()`, que finaliza a construção automática do painel,
 * cria os `HWND`s da janela e de todos os controles registrados, ajusta a altura
 * da janela ao conteúdo, torna a janela visível (`SW_SHOW`) e coloca o foco
 * no primeiro controle com `WS_TABSTOP`.
 *
 * Se `ui` ou sua janela interna for nula, a chamada é ignorada com segurança.
 *
 * @param ui Handle válido da interface SUI criado por @ref sui_new.
 *
 * @see sui_new
 * @see sui_run
 */
void sui_show(SUI ui);

/**
 * @brief Executa o loop de eventos da janela e libera toda a memória ao fechar.
 *
 * @details
 * Bloqueia a thread atual executando `oosui::Window::runEventLoop()` até que o
 * usuário feche a janela (`WM_DESTROY` / `PostQuitMessage(0)`).
 *
 * Após o encerramento do loop de mensagens, esta função libera automaticamente:
 * - Todos os componentes (`oosui::Component*`) registrados em `ui->components`;
 * - Todos os contextos de botão (`ButtonContext*`) em `ui->btn_contexts`;
 * - A instância `oosui::Window*` (`ui->window`);
 * - A própria estrutura `SUI_t`.
 *
 * Por fim, atribui `nullptr` (`NULL`) a `*ui_ptr` para evitar ponteiros pendentes (*dangling pointers*).
 *
 * @param ui_ptr Ponteiro para a variável `SUI` que guarda o handle da janela.
 *               Não deve ser `NULL` nem apontar para `NULL`.
 * @return `0` em caso de execução e liberação bem-sucedidas, ou `-1` se `ui_ptr`
 *         ou `*ui_ptr` for nulo.
 *
 * @warning Não utilize o handle `SUI` nem tente acessá-lo após o retorno de @ref sui_run.
 * @see sui_new
 * @see sui_show
 */
int sui_run(SUI* ui_ptr);

/** @} */

/**
 * @name Adição de Controles
 * @{
 */

/**
 * @brief Adiciona um campo de entrada de texto/valores editável à janela.
 *
 * @details
 * Instancia um componente `oosui::Input` com o rótulo informado, armazena-o no
 * mapa interno de `ui` sob a chave `id` e o registra na `oosui::Window` associada.
 *
 * O valor digitado pelo usuário pode ser lido com @ref sui_scanf ou alterado
 * programaticamente com @ref sui_printf.
 *
 * Se `ui` for `NULL`, a função retorna sem efeito.
 *
 * @param ui Handle válido da interface SUI.
 * @param id Identificador inteiro único do campo de entrada na interface.
 * @param label Rótulo exibido acima da caixa de texto (string terminada em nulo).
 *              Se for vazio (`""`), nenhum rótulo é criado.
 *
 * @note Caso `id` já exista no mapa, o ponteiro armazenado para `id` será sobrescrito,
 *       embora o componente anterior permaneça na lista da janela.
 * @see sui_valueoutput
 * @see sui_scanf
 * @see sui_printf
 */
void sui_valueinput(SUI ui, int id, const char* label);

/**
 * @brief Adiciona um campo de saída somente leitura à janela.
 *
 * @details
 * Instancia um componente `oosui::Output` (subclasse de `oosui::Input` configurada
 * como somente leitura via `EM_SETREADONLY`), registra-o no mapa de `ui` sob a
 * chave `id` e o adiciona à `oosui::Window`.
 *
 * O conteúdo exibido pode ser atualizado com @ref sui_printf e também lido com @ref sui_scanf.
 *
 * Se `ui` for `NULL`, a função retorna sem efeito.
 *
 * @param ui Handle válido da interface SUI.
 * @param id Identificador inteiro único do campo de saída na interface.
 * @param label Rótulo exibido acima do campo somente leitura.
 *
 * @see sui_valueinput
 * @see sui_printf
 * @see sui_scanf
 */
void sui_valueoutput(SUI ui, int id, const char* label);

/**
 * @brief Adiciona um botão clicável à janela.
 *
 * @details
 * Instancia um componente `oosui::Button` com o texto fornecido, associa-o ao
 * identificador `id` no mapa de componentes de `ui` e o adiciona à `oosui::Window`.
 *
 * Para responder a cliques do usuário, registre uma função callback após criar
 * o botão utilizando @ref sui_setcallback.
 *
 * Se `ui` for `NULL`, a função retorna sem efeito.
 *
 * @param ui Handle válido da interface SUI.
 * @param id Identificador inteiro único do botão na interface.
 * @param label Texto exibido no centro do botão.
 *
 * @see sui_setcallback
 */
void sui_button(SUI ui, int id, const char* label);

/** @} */

/**
 * @name Eventos, Callbacks e Alertas
 * @{
 */

/**
 * @brief Associa uma função de callback ao clique de um botão existente.
 *
 * @details
 * Localiza o componente identificado por `id` no mapa de `ui` e verifica por
 * meio de `dynamic_cast<oosui::Button*>` se trata-se de um botão. Em caso positivo,
 * aloca um `ButtonContext` interno e registra @ref internal_btn_cb no botão.
 *
 * Quando o botão for clicado, o estado `last_id` de `ui` é atualizado com `id`,
 * `last_userdata` é atualizado com `user_data` do contexto (atualmente `nullptr`)
 * e a função `cb(ui)` é invocada.
 *
 * Se `ui` for `NULL` ou `id` não corresponder a um `oosui::Button`, nenhuma ação é tomada.
 *
 * @param ui Handle válido da interface SUI.
 * @param id Identificador do botão previamente criado com @ref sui_button.
 * @param cb Ponteiro para a função callback com assinatura @ref sui_callback_t.
 *
 * @note Deve ser chamada **após** @ref sui_button para o mesmo `id`.
 * @see sui_button
 * @see sui_get_id
 * @see sui_get_userdata
 */
void sui_setcallback(SUI ui, int id, sui_callback_t cb);

/**
 * @brief Recupera o identificador (`id`) do último botão cujo callback foi disparado.
 *
 * @details
 * Permite que uma única função de callback identifique qual botão originou o evento
 * quando múltiplos botões compartilham o mesmo handler.
 *
 * @param ui Handle válido da interface SUI.
 * @return O `id` do último botão acionado, ou `-1` se `ui` for `NULL` ou se nenhum
 *         callback de botão tiver sido disparado até o momento.
 *
 * @see sui_setcallback
 * @see sui_get_userdata
 */
int sui_get_id(SUI ui);

/**
 * @brief Recupera o ponteiro de dado de usuário associado ao último callback disparado.
 *
 * @details
 * Retorna o campo `last_userdata` retido na estrutura @ref SUI_t durante a última
 * execução de @ref internal_btn_cb.
 *
 * @param ui Handle válido da interface SUI.
 * @return Ponteiro `void*` armazenado para o último callback disparado, ou `NULL` (`nullptr`)
 *         se `ui` for `NULL` ou se nenhum dado de usuário tiver sido associado.
 *
 * @note Na versão 0.5, @ref sui_setcallback não recebe um parâmetro de dado de usuário e
 *       inicializa `user_data` internamente como `nullptr`; portanto, esta função retorna
 *       `NULL` a menos que esse campo seja preenchido internamente.
 * @see sui_setcallback
 * @see sui_get_id
 */
void* sui_get_userdata(SUI ui);

/**
 * @brief Exibe uma caixa de diálogo modal de alerta com formatação estilo `printf`.
 *
 * @details
 * Formata a mensagem usando `vsnprintf` com os argumentos variádicos fornecidos e
 * chama `oosui::ShowMessage()` utilizando o título fixo `"Alerta"`.
 * Se `ui` e sua janela forem válidos, a caixa de mensagem é modal em relação ao `HWND`
 * da janela principal; caso contrário, utiliza `NULL` como janela pai.
 *
 * @param ui Handle da interface SUI (pode ser `NULL`, usando `NULL` como janela pai).
 * @param format String de formato compatível com `printf`.
 * @param ... Argumentos variádicos correspondentes aos especificadores em `format`.
 *
 * @see oosui::ShowMessage
 */
void sui_alert(SUI ui, const char* format, ...);

/** @} */

/**
 * @name Leitura e Escrita Formatada (estilo stdio)
 * @{
 */

/**
 * @brief Lê e converte o texto atual de um campo de entrada ou saída usando formato `scanf`.
 *
 * @details
 * Recupera o componente associado a `id` e realiza `dynamic_cast<oosui::Input*>`.
 * Como `oosui::Output` herda publicamente de `oosui::Input`, a leitura funciona
 * tanto para campos criados com @ref sui_valueinput quanto com @ref sui_valueoutput.
 *
 * Em seguida obtém o texto atual em UTF-8 via `input->getText()` e aplica
 * `vsscanf()` com a string `format` e os ponteiros passados em `...`.
 *
 * @param ui Handle válido da interface SUI.
 * @param id Identificador do componente (`Input` ou `Output`) a ser lido.
 * @param format String de formato compatível com `scanf`/`sscanf`.
 * @param ... Ponteiros de destino onde os valores convertidos serão gravados.
 * @return Número de itens de entrada atribuídos com sucesso (retorno de `vsscanf`),
 *         ou `0` se `ui` for `NULL` ou `id` não corresponder a um `Input`/`Output`.
 *
 * @warning Garanta que os tipos dos ponteiros passados correspondam exatamente aos
 *          especificadores em `format` e que buffers de strings possuam tamanho suficiente.
 * @see sui_printf
 * @see sui_valueinput
 * @see sui_valueoutput
 */
int sui_scanf(SUI ui, int id, const char* format, ...);

/**
 * @brief Formata um texto estilo `printf` e o atribui a um campo de entrada ou saída.
 *
 * @details
 * Localiza o componente `id` e verifica se é um `oosui::Input*` (incluindo
 * `oosui::Output*`). Calcula o tamanho exato necessário com `vsnprintf(nullptr, 0, ...)`,
 * formata a string em um buffer temporário dinâmico e atualiza o texto do controle
 * via `input->setText()`.
 *
 * @param ui Handle válido da interface SUI.
 * @param id Identificador do componente (`Input` ou `Output`) a ser atualizado.
 * @param format String de formato compatível com `printf`.
 * @param ... Argumentos variádicos correspondentes aos especificadores em `format`.
 * @return Quantidade de caracteres escritos (excluindo o terminador nulo), ou `0`
 *         se `ui` for `NULL` ou se `id` não corresponder a um `Input`/`Output`.
 *         Caso `vsnprintf` retorne erro negativo, retorna esse código negativo sem alterar o texto.
 *
 * @see sui_scanf
 * @see sui_valueinput
 * @see sui_valueoutput
 */
int sui_printf(SUI ui, int id, const char* format, ...);

/** @} */

/** @} */ // fim do grupo sui_c_api

#ifdef __cplusplus
}
#endif

#endif // SUI_H
