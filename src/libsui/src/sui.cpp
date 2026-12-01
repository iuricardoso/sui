/**
 * @file sui.cpp
 * @brief Implementação da ponte (bridge) entre a API C (@ref sui.h) e a camada C++ (@ref oosui.hpp).
 *
 * @details
 * Este arquivo define a representação concreta do tipo opaco @ref SUI_t, a estrutura
 * auxiliar @ref ButtonContext e o adaptador de callback @ref internal_btn_cb, além
 * de implementar todas as funções `extern "C"` declaradas em @ref sui.h.
 *
 * @see sui.h
 * @see oosui.hpp
 */

#include "sui.h"
#include "oosui.hpp"

#include <map>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdarg>

/**
 * @defgroup sui_c_internal Ponte Interna C -> C++ (sui.cpp)
 * @brief Estruturas e funções internas que conectam a API C à camada orientada a objetos OOSUI.
 * @{
 */

/**
 * @brief Contexto interno usado para repassar cliques de `oosui::Button` para callbacks em C.
 *
 * @details
 * Como `oosui::Button::ClickCallback` recebe `(Component& sender, void* userData)` e
 * @ref sui_callback_t recebe apenas `(SUI ui)`, um ponteiro para `ButtonContext` é
 * passado como `userData` ao botão C++ para recuperar o `SUI`, o `id` e o callback C.
 */
struct ButtonContext {
    SUI ui;              ///< Ponteiro para a instância SUI proprietária do botão.
    int id;              ///< Identificador inteiro do botão registrado pelo usuário.
    sui_callback_t cb;   ///< Ponteiro para a função callback em C registrada via sui_setcallback().
    void* user_data;     ///< Dado de usuário associado ao contexto no registro (inicializado como `nullptr` na v0.5).
};

/**
 * @brief Definição interna do tipo opaco @ref SUI_t (referenciado como @ref SUI).
 *
 * @details
 * Armazena a janela principal C++, o mapeamento de IDs para componentes, a lista de
 * contextos de botão para liberação segura ao encerrar e o estado retido do último
 * callback disparado.
 */
struct SUI_t {
    oosui::Window* window;                       ///< Ponteiro para a janela principal OOSUI gerenciada pela instância SUI.
    std::map<int, oosui::Component*> components; ///< Mapa que associa IDs inteiros aos componentes Input, Output e Button criados.
    std::vector<ButtonContext*> btn_contexts;    ///< Lista de contextos de callback alocados para liberação em sui_run().

    int last_id;                                 ///< ID do último botão cujo callback foi disparado (`-1` inicialmente).
    void* last_userdata;                         ///< Ponteiro `user_data` do último callback disparado (`nullptr` inicialmente).
};

/** @} */ // fim do grupo sui_c_internal

extern "C" {

SUI sui_new(const char* title) {
    SUI ui = new SUI_t;
    ui->window = new oosui::Window(title);
    ui->last_id = -1;
    ui->last_userdata = nullptr;
    return ui;
}

void sui_valueinput(SUI ui, int id, const char* label) {
    if (!ui) return;
    oosui::Input* input = new oosui::Input(label);
    ui->components[id] = input;
    ui->window->addComponent(input);
}

void sui_valueoutput(SUI ui, int id, const char* label) {
    if (!ui) return;
    oosui::Output* output = new oosui::Output(label);
    ui->components[id] = output;
    ui->window->addComponent(output);
}

void sui_button(SUI ui, int id, const char* label) {
    if (!ui) return;
    oosui::Button* btn = new oosui::Button(label);
    ui->components[id] = btn;
    ui->window->addComponent(btn);
}

/**
 * @ingroup sui_c_internal
 * @brief Callback adaptador interno C++ que aciona o callback em C do usuário.
 *
 * @details
 * Converte `userData` para `ButtonContext*`, atualiza `last_id` e `last_userdata`
 * na estrutura @ref SUI_t e invoca `ctx->cb(ctx->ui)`.
 *
 * @param sender Referência ao botão (`oosui::Button`) que originou o evento (não utilizado diretamente).
 * @param userData Ponteiro para o `ButtonContext` associado ao botão clicado.
 */
static void internal_btn_cb(oosui::Component& sender, void* userData) {
    ButtonContext* ctx = static_cast<ButtonContext*>(userData);
    if (ctx && ctx->cb) {
        // Atualiza o estado da estrutura SUI com as propriedades do botão que ativou o evento
        ctx->ui->last_id = ctx->id;
        ctx->ui->last_userdata = ctx->user_data;

        // Dispara o callback C
        ctx->cb(ctx->ui);
    }
}

void sui_setcallback(SUI ui, int id, sui_callback_t cb) {
    if (!ui) return;

    oosui::Component* comp = ui->components[id];
    oosui::Button* btn = dynamic_cast<oosui::Button*>(comp);

    if (btn) {
        // Agora armazenamos o ponteiro "data" dentro do contexto do botão
        ButtonContext* ctx = new ButtonContext{ui, id, cb, nullptr};
        ui->btn_contexts.push_back(ctx);
        btn->setCallback(internal_btn_cb, ctx);
    }
}

int sui_get_id(SUI ui) {
    if (!ui) return -1;
    return ui->last_id;
}

void* sui_get_userdata(SUI ui) {
    if (!ui) return nullptr;
    return ui->last_userdata;
}

void sui_alert(SUI ui, const char* format, ...) {
    va_list args;
    va_start(args, format);

    // Calcula o tamanho necessário do buffer
    va_list args_copy;
    va_copy(args_copy, args);
    int len = vsnprintf(nullptr, 0, format, args_copy);
    va_end(args_copy);

    if (len >= 0) {
        std::vector<char> buffer(len + 1);
        vsnprintf(buffer.data(), len + 1, format, args);

        // Obtém o HWND da janela principal se a UI for válida, senão usa NULL
        HWND hwnd = (ui && ui->window) ? ui->window->getHWND() : NULL;

        // Chama a função da oosui, utilizando "Alerta" como título padrão
        oosui::ShowMessage(hwnd, std::string(buffer.data()), "Alerta");
    }

    va_end(args);
}

int sui_scanf(SUI ui, int id, const char* format, ...) {
    if (!ui) return 0;

    oosui::Component* comp = ui->components[id];
    // Cast para Input permite buscar o texto tanto de Inputs normais quanto de Outputs
    oosui::Input* input = dynamic_cast<oosui::Input*>(comp);

    if (input) {
        std::string text = input->getText();

        va_list args;
        va_start(args, format);
        int res = vsscanf(text.c_str(), format, args);
        va_end(args);

        return res;
    }
    return 0;
}

int sui_printf(SUI ui, int id, const char* format, ...) {
    if (!ui) return 0;

    oosui::Component* comp = ui->components[id];
    oosui::Input* input = dynamic_cast<oosui::Input*>(comp);

    if (input) {
        va_list args;
        va_start(args, format);

        // Calcula o tamanho necessário do buffer
        va_list args_copy;
        va_copy(args_copy, args);
        int len = vsnprintf(nullptr, 0, format, args_copy);
        va_end(args_copy);

        if (len >= 0) {
            std::vector<char> buffer(len + 1);
            vsnprintf(buffer.data(), len + 1, format, args);
            input->setText(std::string(buffer.data()));
        }

        va_end(args);
        return len;
    }
    return 0;
}

void sui_show(SUI ui) {
    if (ui && ui->window) {
        ui->window->show();
    }
}

int sui_run(SUI* ui_ptr) {
    if (!ui_ptr || !*ui_ptr) return -1;
    SUI ui = *ui_ptr;

    if (ui->window) {
        ui->window->runEventLoop();
    }

    // Liberações de memória ao fechar a janela
    for (auto const& [id, comp] : ui->components) {
        delete comp;
    }
    for (auto* ctx : ui->btn_contexts) {
        delete ctx;
    }
    delete ui->window;
    delete ui;

    *ui_ptr = nullptr;
    return 0;
}

} // extern "C"
