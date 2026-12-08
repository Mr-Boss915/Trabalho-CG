#pragma once
#include <string>
#include "Scene.h"
#include "Renderer.h"
#include "SceneEditor.h"

// terminal do visualizador
class SceneConsole {
public:
    SceneConsole(Scene&, SceneEditor&, const Renderer&, int W, int H);

    // clique acerta (idx>=0) ou erra (idx<0) um objeto
    void onPick(int idx, const HitRecord& hit, const Ray& ray, int px, int py);

    //interpreta o console
    bool execute(const std::string& line, bool& quit);

    void resetPick() { hasHit_ = false; }   // apos abrir outra cena
    void printSelected() const;     // printa a funcao ou objeto sendo ativo
    void printCamera() const;
    static void printHelp();

private:
    Scene& scene_;
    SceneEditor& ed_;
    const Renderer& rend_;
    int   W_, H_;

    bool        hasHit_ = false;
    HitRecord   lastHit_;
    int         lastIdx_ = -1, lastPx_ = 0, lastPy_ = 0;

    bool need(bool cond, const char* msg) const;
};
