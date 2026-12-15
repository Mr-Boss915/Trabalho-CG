#pragma once
#include <SDL3/SDL.h>
#include <functional>
#include <string>
#include <vector>
#include "Color.h"
#include "Scene.h"
#include "SceneEditor.h"

// Painel lateral do visualizador (modo imediato, desenhado com SDL_RenderDebugText).
// Abas: Objeto (selecao, modo/eixo, transformacoes, pivot), Camera (eye/at, d, janela,
// projecao, zoom) e Luzes (todas as luzes e a ambiente). Todo botao tem a mesma funcao
// de uma tecla ou de um comando do terminal.
class Gui {
public:
    static constexpr int PanelW = 320;
    static constexpr int MinH = 640;

    Gui(Scene& scene, SceneEditor& editor) : scene_(scene), ed_(editor) {}

    void draw(SDL_Renderer* ren, int x0, int h);       // reconstroi a lista de widgets
    bool mouseDown(float x, float y);                   // true se acertou um botao
    void mouseUp() { held_ = nullptr; }
    bool tick(Uint64 now);                              // repeticao ao segurar; true se agiu
    bool wantsRedraw = false;
    float unit = 1.f;                                   // passo de translacao (unidade da cena)
    bool  savePressed = false;                          // botao "Salvar imagem"

private:
    struct Widget { SDL_FRect r; std::function<void()> fn; bool repeat; };
    Scene& scene_;
    SceneEditor& ed_;
    std::vector<Widget> widgets_;
    std::function<void()> held_;
    Uint64 nextRepeat_ = 0;
    int tab_ = 0, light_ = 0;
    float stepMul_ = 1.f;

    // Hora do dia: a primeira luz pontual vira o "sol". A posicao escrita no .txt e o MEIO-DIA
    // (ponto mais alto); as 6h e as 18h ela fica na altura do alvo da camera, a +-R em x.
    float hour_ = 12.f;
    bool  sunInit_ = false;
    int   sunIdx_ = -1;
    Vector3 sunBase_, sunApplied_;
    Color   sunColBase_;
    void syncSun();                  // detecta cena nova ou posicao editada a mao
    void applySun();                 // calcula posicao e cor para hour_

    // contexto de desenho
    SDL_Renderer* ren_ = nullptr;
    float x0_ = 0, y_ = 0;

    void text(float x, float y, const std::string& s, Uint8 r = 230, Uint8 g = 230, Uint8 b = 230);
    void button(float x, float w, const std::string& label, bool active, std::function<void()> fn, bool repeat = false);
    void stepper(const std::string& label, float value, std::function<void(float)> set, float step, int dec = 3);
    void header(const std::string& s);

    void tabObject(); void tabCamera(); void tabLights();
    float modeStep() const;
};
