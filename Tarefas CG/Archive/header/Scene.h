#pragma once
#include <memory>
#include <vector>
#include "Camera.h"
#include "Janela.h"
#include "Object.h"
#include "PointLight.h"

enum class Projection { Perspective, Orthographic, Oblique };

class Scene{
public:
    Camera camera;
    Janela janela;
    Projection projection = Projection::Perspective;
    // Obliqua: o eixo de profundidade e desenhado na tela com esse angulo (graus,
    // a partir do eixo x da janela) e com essa escala por unidade de profundidade.
    // Cavaleira: k=1 ; Cabinet: k=0.5
    float  obliqueAngle = 45.f;
    float  obliqueK     = 0.5f;
    Color  ambientLight{.1f,.1f,.1f};
    Color  background{.03f,.04f,.08f};
    std::vector<std::shared_ptr<Object>> objects;
    std::vector<PointLight> lights;
};
