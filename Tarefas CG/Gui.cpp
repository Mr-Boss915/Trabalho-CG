#include "Gui.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <typeinfo>

static Vector3 addc(Vector3 v, int k, float d) { (k == 0 ? v.x : k == 1 ? v.y : v.z) += d; return v; }

static std::string fmt(float v, int dec) {
    char b[32]; std::snprintf(b, sizeof b, "%.*f", dec, v); return b;
}

void Gui::text(float x, float y, const std::string& s, Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(ren_, r, g, b, 255);
    SDL_RenderDebugText(ren_, x, y, s.c_str());
}

void Gui::header(const std::string& s) {
    y_ += 4;
    SDL_SetRenderDrawColor(ren_, 50, 60, 80, 255);
    SDL_FRect r{ x0_ + 4, y_, PanelW - 8.f, 16 };
    SDL_RenderFillRect(ren_, &r);
    text(x0_ + 10, y_ + 4, s, 255, 220, 120);
    y_ += 20;
}

// botao na linha atual; x e relativo ao painel
void Gui::button(float x, float w, const std::string& label, bool active, std::function<void()> fn, bool repeat) {
    SDL_FRect r{ x0_ + x, y_, w, 18 };
    if (active) SDL_SetRenderDrawColor(ren_, 40, 120, 200, 255);
    else        SDL_SetRenderDrawColor(ren_, 70, 70, 80, 255);
    SDL_RenderFillRect(ren_, &r);
    SDL_SetRenderDrawColor(ren_, 140, 140, 150, 255);
    SDL_RenderRect(ren_, &r);
    float tx = r.x + (w - 8.f * label.size()) / 2.f;
    text(tx, r.y + 5, label, 255, 255, 255);
    widgets_.push_back({ r, std::move(fn), repeat });
}

// linha:  rotulo   valor   [-] [+]
void Gui::stepper(const std::string& label, float value, std::function<void(float)> add, float step, int dec) {
    text(x0_ + 10, y_ + 5, label);
    text(x0_ + 110, y_ + 5, fmt(value, dec), 160, 255, 160);
    button(PanelW - 96, 40, "-", false, [=] { add(-step); }, true);
    button(PanelW - 50, 40, "+", false, [=] { add(+step); }, true);
    y_ += 22;
}

float Gui::modeStep() const {
    switch (ed_.mode) {
    case SceneEditor::Mode::Translate: return 5.f * unit * stepMul_;
    case SceneEditor::Mode::Scale:     return 0.05f * stepMul_;
    case SceneEditor::Mode::Shear:     return 0.05f * stepMul_;
    default:                           return 5.f * stepMul_;
    }
}

void Gui::draw(SDL_Renderer* ren, int x0, int h) {
    ren_ = ren; x0_ = float(x0); y_ = 6;
    widgets_.clear();
    SDL_SetRenderDrawColor(ren, 28, 30, 38, 255);
    SDL_FRect bg{ x0_, 0, float(PanelW), float(h) };
    SDL_RenderFillRect(ren, &bg);

    // abas
    const char* names[] = { "Objeto", "Camera", "Luzes" };
    for (int i = 0; i < 3; ++i)
        button(6 + i * 104.f, 100, names[i], tab_ == i, [this, i] { tab_ = i; });
    y_ += 24;

    if (tab_ == 0) tabObject();
    else if (tab_ == 1) tabCamera();
    else tabLights();

    header("Geral");
    button(6, 150, "Salvar imagem (F2)", false, [this] { savePressed = true; });
    button(162, 150, "Fechar: Esc", false, [] {});
    y_ += 22;
}

void Gui::tabObject() {
    using M = SceneEditor::Mode; using A = SceneEditor::Axis;
    int sel = ed_.selected();
    header("Selecao (clique na imagem ou Tab)");
    if (sel < 0) text(x0_ + 10, y_ + 4, "nenhum objeto selecionado", 255, 160, 160);
    else {
        std::string n = typeid(*ed_.baseObject(sel)).name();
        while (!n.empty() && std::isdigit((unsigned char)n[0])) n.erase(0, 1);
        text(x0_ + 10, y_ + 4, "#" + std::to_string(sel) + "  " + n, 160, 255, 160);
    }
    y_ += 20;
    button(6, 150, "Proximo objeto", false, [this] { ed_.selectNext(); });
    button(162, 150, "Desselecionar", false, [this] { ed_.deselect(); });
    y_ += 22;

    header("Transformacao");
    struct { const char* l; M m; } ms[] = { {"Transl.", M::Translate}, {"Rotacao", M::Rotate}, {"Rot.olhar", M::RotateView}, {"Escala", M::Scale}, {"Cisalh.", M::Shear} };
    for (int i = 0; i < 3; ++i) button(6 + i * 104.f, 100, ms[i].l, ed_.mode == ms[i].m, [this, m = ms[i].m] { ed_.mode = m; });
    y_ += 22;
    for (int i = 3; i < 5; ++i) button(6 + (i - 3) * 104.f, 100, ms[i].l, ed_.mode == ms[i].m, [this, m = ms[i].m] { ed_.mode = m; });
    button(214, 100, "Espelho", false, [this] { ed_.mirror(); });
    y_ += 22;
    struct { const char* l; A a; } as[] = { {"X", A::X}, {"Y", A::Y}, {"Z", A::Z}, {"Todos", A::All} };
    text(x0_ + 10, y_ + 5, "Eixo:");
    for (int i = 0; i < 4; ++i) button(60 + i * 62.f, 58, as[i].l, ed_.axis == as[i].a, [this, a = as[i].a] { ed_.axis = a; });
    y_ += 24;

    float st = modeStep();
    static const char* unitName[] = { "translacao", "graus", "graus (olhar)", "fator", "cisalh." };
    text(x0_ + 10, y_ + 5, std::string("Passo: ") + unitName[int(ed_.mode)]);
    text(x0_ + 200, y_ + 5, fmt(st, 3), 160, 255, 160);
    y_ += 20;
    button(6, 96, "- (menor)", false, [this] { stepMul_ = std::max(0.1f, stepMul_ / 2.f); });
    button(106, 96, "+ (maior)", false, [this] { stepMul_ = std::min(20.f, stepMul_ * 2.f); });
    y_ += 24;
    text(x0_ + 10, y_ + 5, "Aplicar ao objeto:");
    button(168, 70, "- passo", false, [this, st] { ed_.apply(-st); }, true);
    button(242, 70, "+ passo", false, [this, st] { ed_.apply(+st); }, true);
    y_ += 24;
    button(6, 150, "Resetar objeto", false, [this] { ed_.resetSelected(); });
    y_ += 22;

    header("Pivot (centro da rotacao/escala)");
    Vector3 p = ed_.pivot();
    float ps = 5.f * unit;
    stepper("pivot x", p.x, [this](float d) { ed_.setPivot(addc(ed_.pivot(), 0, d)); }, ps);
    stepper("pivot y", p.y, [this](float d) { ed_.setPivot(addc(ed_.pivot(), 1, d)); }, ps);
    stepper("pivot z", p.z, [this](float d) { ed_.setPivot(addc(ed_.pivot(), 2, d)); }, ps);

    if (sel >= 0) {
        header("Matriz acumulada (objeto -> mundo)");
        const Mat4& Mx = ed_.matrix(sel);
        for (int r = 0; r < 4; ++r) {
            char b[64];
            std::snprintf(b, sizeof b, "%7.3f %7.3f %7.3f %7.3f", Mx.m[r][0], Mx.m[r][1], Mx.m[r][2], Mx.m[r][3]);
            text(x0_ + 10, y_ + 2, b, 200, 200, 255);
            y_ += 12;
        }
    }
}

void Gui::tabCamera() {
    header("Projecao");
    button(6, 100, "Perspectiva", scene_.projection == Projection::Perspective, [this] { ed_.setProjection(Projection::Perspective); });
    button(110, 100, "Ortografica", scene_.projection == Projection::Orthographic, [this] { ed_.setProjection(Projection::Orthographic); });
    button(214, 100, "Obliqua", scene_.projection == Projection::Oblique, [this] { ed_.setProjection(Projection::Oblique); });
    y_ += 24;
    if (scene_.projection == Projection::Oblique) {
        stepper("angulo", scene_.obliqueAngle, [this](float d) { scene_.obliqueAngle += d; }, 5.f, 1);
        stepper("k (prof.)", scene_.obliqueK, [this](float d) { scene_.obliqueK = std::max(0.f, scene_.obliqueK + d); }, 0.1f, 2);
    }

    header("Zoom (campo de visao)");
    text(x0_ + 10, y_ + 5, "fator " + fmt(ed_.zoomFactor(), 2), 160, 255, 160);
    button(150, 76, "Zoom in", false, [this] { ed_.zoom(1.1f); }, true);
    button(232, 76, "Zoom out", false, [this] { ed_.zoom(1.f / 1.1f); }, true);
    y_ += 24;

    header("Posicao (Eye) e visada (At)");
    float s = 0.2f * unit;    //rate 
    Vector3 e = ed_.eye(), t = ed_.target();
    stepper("eye x", e.x, [this](float d) { ed_.setEye(addc(ed_.eye(), 0, d)); }, s);
    stepper("eye y", e.y, [this](float d) { ed_.setEye(addc(ed_.eye(), 1, d)); }, s);
    stepper("eye z", e.z, [this](float d) { ed_.setEye(addc(ed_.eye(), 2, d)); }, s);
    stepper("at x", t.x, [this](float d) { ed_.setTarget(addc(ed_.target(), 0, d)); }, s);
    stepper("at y", t.y, [this](float d) { ed_.setTarget(addc(ed_.target(), 1, d)); }, s);
    stepper("at z", t.z, [this](float d) { ed_.setTarget(addc(ed_.target(), 2, d)); }, s);

    header("Distancia focal d e janela");
    const Janela& j = scene_.janela;
    float d = Renderer::windowDistance(scene_);
    stepper("d", d, [this](float d0) { ed_.setWindowD(std::max(0.01f, Renderer::windowDistance(scene_) + d0)); }, 5.f * unit);
    // editar um limite: a janela base e recalculada para que a exibida (com zoom) fique como pedido
    float lo[4] = { j.xmin(), j.xmax(), j.ymin(), j.ymax() };
    const char* nm[4] = { "xmin", "xmax", "ymin", "ymax" };
    for (int k = 0; k < 4; ++k)
        stepper(nm[k], lo[k], [this, k](float d) {
            const Janela& jj = scene_.janela;
            float b[4] = { jj.xmin(), jj.xmax(), jj.ymin(), jj.ymax() };
            b[k] += d;
            if (b[1] - b[0] < 1e-3f || b[3] - b[2] < 1e-3f) return;
            float z = ed_.zoomFactor();
            float cx = (b[0] + b[1]) / 2, cy = (b[2] + b[3]) / 2, hx = (b[1] - b[0]) / 2 * z, hy = (b[3] - b[2]) / 2 * z;
            ed_.setWindowBounds(cx - hx, cx + hx, cy - hy, cy + hy);
            }, 0.01f);

    y_ += 4;
    button(6, 150, "Resetar camera", false, [this] { ed_.resetCamera(); });
    y_ += 22;
}

// ---- sol (luz pontual) controlado pela hora do dia ----
void Gui::syncSun() {
    int idx = -1;
    for (int i = 0; i < int(scene_.lights.size()); ++i)
        if (scene_.lights[i].type() == LightType::Point) { idx = i; break; }
    if (idx < 0) { sunIdx_ = -1; sunInit_ = false; return; }
    const PointLight& L = scene_.lights[idx];
    Vector3 p = L.position();
    bool moved = !sunInit_ || idx != sunIdx_ ||
        std::fabs(p.x - sunApplied_.x) + std::fabs(p.y - sunApplied_.y) + std::fabs(p.z - sunApplied_.z) > 1e-4f;
    if (moved) {                      // cena nova ou posicao editada: o que esta la vira o meio-dia
        sunIdx_ = idx; sunInit_ = true;
        sunBase_ = p; sunColBase_ = L.intensity(); sunApplied_ = p; hour_ = 12.f;
    }
}

void Gui::applySun() {
    if (sunIdx_ < 0) return;
    const float kPi = 3.14159265f;
    float phi = (hour_ - 12.f) / 6.f * (kPi / 2.f);          // -90 graus (6h) ... 0 (12h) ... +90 graus (18h)
    Vector3 t = ed_.target();
    float R = std::max(0.05f, sunBase_.y - t.y);              // altura do sol acima do alvo
    float c = std::cos(phi), sn = std::sin(phi);
    Vector3 p(sunBase_.x + R * sn, t.y + R * (0.35f + 0.65f * c), sunBase_.z);  // arco no plano x-y; meio-dia = sunBase_; as 6h/18h o sol ja esta 35% acima do alvo
    // sol baixo: mais fraco e alaranjado
    float k = 0.65f + 0.35f * c;
    float warm = 1.f - c;                                      // 0 ao meio-dia, 1 no horizonte
    Color base = sunColBase_;
    Color col(base.r * k, base.g * k * (1.f - 0.2f * warm), base.b * k * (1.f - 0.45f * warm));
    PointLight& L = scene_.lights[sunIdx_];
    L.setPosition(p);
    L.setIntensity(col);
    sunApplied_ = p;
}

void Gui::tabLights() {
    syncSun();
    header("Hora do dia (luz pontual = sol)");
    if (sunIdx_ < 0) {
        text(x0_ + 10, y_ + 4, "a cena nao tem luz pontual", 255, 160, 160);
        y_ += 20;
    }
    else {
        int hh = int(hour_), mm = int((hour_ - hh) * 60.f + 0.5f);
        char b[32]; std::snprintf(b, sizeof b, "%02d:%02d", hh, mm % 60);
        text(x0_ + 10, y_ + 5, "hora"); text(x0_ + 110, y_ + 5, b, 160, 255, 160);
        button(PanelW - 96, 40, "-", false, [this] { hour_ = std::max(6.f, hour_ - 0.25f); applySun(); }, true);
        button(PanelW - 50, 40, "+", false, [this] { hour_ = std::min(18.f, hour_ + 0.25f); applySun(); }, true);
        y_ += 22;
        button(6, 74, "6h", false, [this] { hour_ = 6.f; applySun(); });
        button(84, 74, "9h", false, [this] { hour_ = 9.f; applySun(); });
        button(162, 74, "Meio-dia", hour_ == 12.f, [this] { hour_ = 12.f; applySun(); });
        button(240, 74, "15h", false, [this] { hour_ = 15.f; applySun(); });
        y_ += 22;
        button(6, 74, "18h", false, [this] { hour_ = 18.f; applySun(); });
        text(x0_ + 90, y_ + 5, "12h = ponto mais alto", 150, 150, 170);
        y_ += 22;
    }


    header("Luz ambiente");
    Color a = scene_.ambientLight;
    stepper("ambiente r", a.r, [this](float d) { scene_.ambientLight.r = std::clamp(scene_.ambientLight.r + d, 0.f, 1.f); }, 0.05f, 2);
    stepper("ambiente g", a.g, [this](float d) { scene_.ambientLight.g = std::clamp(scene_.ambientLight.g + d, 0.f, 1.f); }, 0.05f, 2);
    stepper("ambiente b", a.b, [this](float d) { scene_.ambientLight.b = std::clamp(scene_.ambientLight.b + d, 0.f, 1.f); }, 0.05f, 2);

    header("Fontes de luz");
    int n = int(scene_.lights.size());
    if (n == 0) { text(x0_ + 10, y_ + 4, "a cena nao tem luzes"); y_ += 20; return; }
    light_ = std::clamp(light_, 0, n - 1);
    static const char* tn[] = { "Pont.", "Dir.", "Spot" };
    for (int i = 0; i < n; ++i) {
        std::string lb = "L" + std::to_string(i) + " " + tn[int(scene_.lights[i].type())];
        button(6 + (i % 3) * 104.f, 100, lb, light_ == i, [this, i] { light_ = i; });
        if (i % 3 == 2 || i == n - 1) y_ += 22;
    }
    PointLight& L = scene_.lights[light_];
    y_ += 2;
    float s = 10.f * unit;
    if (L.type() != LightType::Directional) {
        Vector3 p = L.position();
        stepper("pos x", p.x, [&L](float d) { L.setPosition(addc(L.position(), 0, d)); }, s);
        stepper("pos y", p.y, [&L](float d) { L.setPosition(addc(L.position(), 1, d)); }, s);
        stepper("pos z", p.z, [&L](float d) { L.setPosition(addc(L.position(), 2, d)); }, s);
    }
    if (L.type() != LightType::Point) {
        Vector3 d = L.direction();
        stepper("dir x", d.x, [&L](float dd) { L.setDirection(addc(L.direction(), 0, dd)); }, 0.1f, 2);
        stepper("dir y", d.y, [&L](float dd) { L.setDirection(addc(L.direction(), 1, dd)); }, 0.1f, 2);
        stepper("dir z", d.z, [&L](float dd) { L.setDirection(addc(L.direction(), 2, dd)); }, 0.1f, 2);
    }
    if (L.type() == LightType::Spot) {
        float o = L.outerDeg(), in = L.innerDeg();
        stepper("abert. ext", o, [&L](float d) { float o2 = L.outerDeg() + d; L.setAngles(o2, std::min(L.innerDeg(), o2)); }, 1.f, 1);
        stepper("abert. int", in, [&L](float d) { L.setAngles(L.outerDeg(), L.innerDeg() + d); }, 1.f, 1);
    }
    Color c = L.intensity();
    stepper("cor r", c.r, [&L](float d) { auto q = L.intensity(); L.setIntensity(Color(std::max(0.f, q.r + d), q.g, q.b)); }, 0.05f, 2);
    stepper("cor g", c.g, [&L](float d) { auto q = L.intensity(); L.setIntensity(Color(q.r, std::max(0.f, q.g + d), q.b)); }, 0.05f, 2);
    stepper("cor b", c.b, [&L](float d) { auto q = L.intensity(); L.setIntensity(Color(q.r, q.g, std::max(0.f, q.b + d))); }, 0.05f, 2);
}

bool Gui::mouseDown(float x, float y) {
    for (auto& w : widgets_) {
        if (x >= w.r.x && x <= w.r.x + w.r.w && y >= w.r.y && y <= w.r.y + w.r.h) {
            auto fn = w.fn;
            fn();
            if (w.repeat) { held_ = fn; nextRepeat_ = SDL_GetTicks() + 350; }
            return true;
        }
    }
    return false;
}

bool Gui::tick(Uint64 now) {
    if (!held_ || now < nextRepeat_) return false;
    nextRepeat_ = now + 70;
    held_();
    return true;
}
