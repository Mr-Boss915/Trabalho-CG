#include "Renderer.h"
#include <limits>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <typeinfo>
#include <thread>
#include <algorithm>


bool Renderer::closestHit(const Scene& s, const Ray& r, HitRecord& hit, int* index)const {
    // STUDENT TODO 3: escolher a intersecao mais proxima.
    bool  found = false;
    float closest = std::numeric_limits<float>::infinity();

    for (size_t i = 0;i < s.objects.size();++i) {
        const auto& o = s.objects[i];
        HitRecord h;
        if (o->intersect(r, eps_, closest, h)) {
            found = true;
            closest = h.t;
            hit = h;
            if (index) *index = static_cast<int>(i);
        }
    }
    return found;
}

bool Renderer::isInShadow(const Scene& s, const Vector3& p, const Vector3& n, const PointLight& l)const {
    // Raio de sombra do ponto para a luz. Na luz direcional a "distancia" e infinita:
    // qualquer objeto na direcao da luz bloqueia.
    Vector3 d = l.directionTo(p);
    float   dist = l.distanceTo(p);
    float   tMax = std::isinf(dist) ? std::numeric_limits<float>::infinity() : dist - eps_;
    Ray     sr(p + n * eps_, d);

    for (const auto& o : s.objects) {
        HitRecord h;
        if (o->intersect(sr, eps_, tMax, h)) return true;
    }
    return false;
}

Color Renderer::shade(const Scene& s, const Ray& r, const HitRecord& h, bool verbose)const {
    // STUDENT TODO 5: modelo de Phong (ambiente + difusa + especular).
    const Material& m = *h.material;

    // Se o material tem uma textura valida substitui a cor difusa e ambiente pela amostra da textura - apenas para plaano
    bool    hasTex = (m.texture != nullptr) && m.texture->valid();
    Color   surface = hasTex ? m.texture->sample(h.u, h.v) : m.kd;
    Color   ambient = hasTex ? surface : m.ka;

    // usar "ambient"/"surface" devida cor vir da textura
    Color   ambPart = ambient * s.ambientLight;
    Color   out = ambPart;
    Vector3 N = h.normal.normalized();
    Vector3 V = (-r.direction).normalized();

    if (verbose) {
        std::cout << "  Ambiente  = (" << ambPart.r << ", " << ambPart.g << ", " << ambPart.b << ")\n";
    }

    for (const auto& l : s.lights) {
        float att = l.attenuation(h.point);
        if (verbose && l.type() != LightType::Point) {
            std::cout << "  Luz " << (l.type() == LightType::Directional ? "direcional" : "spot")
                << "  fator = " << att << "\n";
        }
        if (att <= 0.f) continue;

        bool shadow = isInShadow(s, h.point, N, l);
        if (verbose) {
            std::cout << "  Sombra    = " << (shadow ? "SIM (luz bloqueada)" : "NAO (luz chega ao ponto)") << "\n";
        }
        if (shadow) continue;
        Vector3 L = l.directionTo(h.point);
        Color   I = l.intensity() * att;
        float   ndotl = std::max(0.f, N.dot(L));
        Color   diff = (surface * I) * ndotl;
        Vector3 R = (2.f * N.dot(L) * N - L).normalized();
        float   rv = std::max(0.f, R.dot(V));
        Color   spec = (m.ks * I) * std::pow(rv, m.shininess);
        out += diff + spec;
        if (verbose) {
            std::cout << "  L         = (" << L.x << ", " << L.y << ", " << L.z << ")\n";
            std::cout << "  N*L       = " << ndotl << "\n";
            std::cout << "  R*V       = " << rv << "   (n = " << m.shininess << ")\n";
            std::cout << "  Difusa    = (" << diff.r << ", " << diff.g << ", " << diff.b << ")\n";
            std::cout << "  Especular = (" << spec.r << ", " << spec.g << ", " << spec.b << ")\n";
        }
    }
    if (verbose) {
        std::cout << "  E = (" << out.r << ", " << out.g << ", " << out.b << ")\n";
    }
    return out.clamped();
}

Color Renderer::centerColor(const Scene& s, bool verbose)const {
    const Vector3 eye = s.camera.getEye();
    const Vector3 dir = (-s.camera.getW()).normalized();
    Ray r(eye, dir);

    HitRecord h;
    int idx = -1;
    bool hit = closestHit(s, r, h, &idx);

    if (verbose) {
        std::cout << std::fixed << std::setprecision(5);
        std::cout << "  PE        = (" << eye.x << ", " << eye.y << ", " << eye.z << ")\n";
        std::cout << "  d         = (" << dir.x << ", " << dir.y << ", " << dir.z << ")\n";
    }

    if (!hit) {
        if (verbose) std::cout << "  O raio nao acertou nenhum objeto: cor = fundo\n";
        return s.background;
    }

    if (verbose) {
        std::cout << "  Objeto    = #" << idx << " (" << typeid(*s.objects[idx]).name() << ")\n";
        std::cout << "  t         = " << h.t << "\n";
        std::cout << "  P         = (" << h.point.x << ", " << h.point.y << ", " << h.point.z << ")\n";
        Vector3 N = h.normal.normalized();
        std::cout << "  N         = (" << N.x << ", " << N.y << ", " << N.z << ")\n";
    }

    Color c = shade(s, r, h, verbose);

    if (verbose) {
        std::cout << "  COR       = (" << c.r << ", " << c.g << ", " << c.b << ")\n";
        std::cout << "  COR 8 bit = (" << int(c.r * 255.f + 0.5f) << ", " << int(c.g * 255.f + 0.5f) << ", " << int(c.b * 255.f + 0.5f) << ")\n";
        std::cout << "======================================\n\n";
    }
    return c;
}

void Renderer::render(const Scene& s, Framebuffer& fb)const {
    // STUDENT TODO 6: loop sobre pixels.
       // A janela agora acompanha a camera: ela fica a uma distancia 'dist' do
       // olho, na direcao do lookAt (-w), e seus eixos sao u (direita) e v (cima).
       //   ponto do pixel = eye + (-w)*dist + u*cx + v*cy
       // Para cameras antigas (olho em (0,0,0) olhando para -z) isso e igual ao
       // calculo anterior: cm = (cx, cy, janela.z).
    float wj = s.janela.getJanela().x;
    float hj = s.janela.getJanela().y;
    float delx = wj / fb.width();
    float dely = hj / fb.height();

    const Vector3 eye = s.camera.getEye();
    const Vector3 u = s.camera.getU();
    const Vector3 v = s.camera.getV();
    const Vector3 w = s.camera.getW();

    // distancia olho -> janela, medida em z (janela.z e a coordenada z do plano)
    float dist = std::abs(eye.z - s.janela.getJanela().z);
    if (dist < 1e-6f) dist = std::abs(s.janela.getJanela().z);
    const Vector3 center = eye + (-w) * dist;   // centro da janela no mundo

    std::cout << " H " << fb.height() << std::endl;
    std::cout << " W " << fb.width() << std::endl;

    for (int y = 0; y < fb.height();++y)
    {
        float cy = hj / 2 - dely / 2.f - dely * y;

        for (int x = 0;x < fb.width();++x) {
            float cx = -wj / 2.f + delx / 2.f + delx * x;
            Vector3 cm = center + u * cx + v * cy;
            Vector3 dr = (cm - eye).normalized();
            Ray r = Ray(eye, dr);

            HitRecord h;
            fb.setPixel(x, y, closestHit(s, r, h) ? shade(s, r, h) : s.background);
        }
    }
    centerColor(s, true);
}


// adaptacoes para o novo modelo de display
float Renderer::windowDistance(const Scene& s) {
    if (s.janela.hasD()) return s.janela.d();
    const Vector3 eye = s.camera.getEye();
    float dist = std::abs(eye.z - s.janela.z());
    if (dist < 1e-6f) dist = std::abs(s.janela.z());
    return dist;
}

// Na ortografica/obliqua a janela e medida no plano do alvo: escala = |eye-alvo|/d,
// assim a troca de projecao mantem o enquadramento e o dolly funciona como zoom.
static float parallelScale(const Scene& s) {
    return (s.camera.getEye() - s.camera.getLookAt()).length() / Renderer::windowDistance(s);
}

static float targetDistance(const Scene& s) {
    return (s.camera.getEye() - s.camera.getLookAt()).length();
}

static Vector3 obliqueShift(const Scene& s) {
    constexpr float PI = 3.14159265358979323846f;
    float a = s.obliqueAngle * PI / 180.f;
    return s.camera.getU() * (std::cos(a) * s.obliqueK) + s.camera.getV() * (std::sin(a) * s.obliqueK);
}

Ray Renderer::pixelRay(const Scene& s, int x, int y, int W, int H)const {
    const Janela& j = s.janela;
    float delx = j.width() / W, dely = j.height() / H;
    float cx = j.xmin() + delx / 2.f + delx * x;
    float cy = j.ymax() - dely / 2.f - dely * y;
    const Vector3 eye = s.camera.getEye();
    const Vector3 u = s.camera.getU(), v = s.camera.getV(), w = s.camera.getW();

    if (s.projection == Projection::Perspective) {
        Vector3 cm = eye + (-w) * windowDistance(s) + u * cx + v * cy;
        return Ray(eye, (cm - eye).normalized());
    }
    float sc = parallelScale(s);
    Vector3 origin = eye + u * (cx * sc) + v * (cy * sc);
    Vector3 dir = -w;
    if (s.projection == Projection::Oblique) {
        // deslocamento medido a partir do plano do alvo: o que esta nele nao se move
        Vector3 sh = obliqueShift(s);
        origin = origin + sh * targetDistance(s);
        dir = dir - sh;
    }
    return Ray(origin, dir.normalized());
}

void Renderer::renderTo(const Scene& s, int W, int H, int step,
    std::vector<uint32_t>& argb, std::vector<int>& ids)const {
    if (step < 1) step = 1;
    argb.assign(size_t(W) * H, 0);
    ids.assign(size_t(W) * H, -1);

    auto to8 = [](float v) { return uint32_t(std::min(255.f, std::max(0.f, v * 255.f + 0.5f))); };

    const int blocksY = (H + step - 1) / step;
    unsigned nT = std::max(1u, std::thread::hardware_concurrency());
    auto work = [&](unsigned tid) {
        for (int by = int(tid); by < blocksY; by += int(nT)) {
            int y0 = by * step;
            for (int x0 = 0;x0 < W;x0 += step) {
                // raio no centro do bloco
                int cx = std::min(W - 1, x0 + step / 2), cy = std::min(H - 1, y0 + step / 2);
                Ray r = pixelRay(s, cx, cy, W, H);
                HitRecord h; int idx = -1;
                Color c = closestHit(s, r, h, &idx) ? shade(s, r, h) : s.background;
                uint32_t px = 0xFF000000u | (to8(c.r) << 16) | (to8(c.g) << 8) | to8(c.b);
                for (int yy = y0; yy < std::min(H, y0 + step); ++yy)
                    for (int xx = x0; xx < std::min(W, x0 + step); ++xx) {
                        argb[size_t(yy) * W + xx] = px;
                        ids[size_t(yy) * W + xx] = idx;
                    }
            }
        }
        };
    std::vector<std::thread> th;
    for (unsigned t = 1;t < nT;++t) th.emplace_back(work, t);
    work(0);
    for (auto& t : th) t.join();
}

int Renderer::pickHit(const Scene& s, int x, int y, int W, int H, HitRecord& hit, Ray* ray)const {
    Ray r = pixelRay(s, x, y, W, H);
    if (ray) *ray = r;
    int idx = -1;
    if (!closestHit(s, r, hit, &idx)) return -1;
    return idx;
}

int Renderer::pickAt(const Scene& s, int x, int y, int W, int H, Vector3* point)const {
    HitRecord h;
    int idx = pickHit(s, x, y, W, H, h);
    if (idx >= 0 && point) *point = h.point;
    return idx;
}

bool Renderer::project(const Scene& s, const Vector3& p, int W, int H, float& sx, float& sy)const {
    const Vector3 eye = s.camera.getEye();
    Vector3 q = p - eye;
    float z = q.dot(-s.camera.getW());          // profundidade ao longo do olhar
    float cx, cy;
    if (s.projection == Projection::Perspective) {
        if (z < 1e-4f) return false;
        float d = windowDistance(s);
        cx = q.dot(s.camera.getU()) / z * d;    // posicao na janela
        cy = q.dot(s.camera.getV()) / z * d;
    }
    else {
        float sc = parallelScale(s);
        Vector3 sh = (s.projection == Projection::Oblique) ? obliqueShift(s) : Vector3(0, 0, 0);
        cx = (q.dot(s.camera.getU()) + (z - targetDistance(s)) * sh.dot(s.camera.getU())) / sc;
        cy = (q.dot(s.camera.getV()) + (z - targetDistance(s)) * sh.dot(s.camera.getV())) / sc;
    }
    const Janela& j = s.janela;
    sx = (cx - j.xmin()) / j.width() * W;
    sy = (j.ymax() - cy) / j.height() * H;
    return true;
}
