#pragma once
#include "Vector3.h"
#include "Color.h"

//   Point       luz pontual: posicao + intensidade
//   Directional luz direcional: so tem DIRECAO (para onde a luz viaja),
//               sem posicao e sem queda com a distancia; os raios sao paralelos.
//   Spot        luz spot: posicao + eixo + abertura

enum class LightType { Point, Directional, Spot };

class PointLight {
    LightType type_;
    Vector3   position_;
    Vector3   direction_;    
    Color     intensity_;
    float     cosInner_;     // cos(angulo interno)
    float     cosOuter_;     // cos(angulo externo)
public:
    PointLight();
    PointLight(const Vector3&, const Color&);                 

    static PointLight Directional(const Vector3& travelDir, const Color&);

    static PointLight Spot(const Vector3& pos, const Vector3& axis, const Color&, float outerDeg, float innerDeg);

    LightType      type()const { return type_; }
    const Vector3& position()const { return position_; }
    const Vector3& direction()const { return direction_; }
    const Color& intensity()const { return intensity_; }

    // edicao pela interface grafica
    void  setPosition(const Vector3& p) { position_ = p; }
    void  setDirection(const Vector3& d) { if (d.length() > 1e-6f) direction_ = d.normalized(); }
    void  setIntensity(const Color& c) { intensity_ = c; }
    float outerDeg()const;
    float innerDeg()const;
    void  setAngles(float outerDeg, float innerDeg);   // so spot

    Vector3 directionTo(const Vector3& p)const;
    float   distanceTo(const Vector3& p)const;
    float   attenuation(const Vector3& p)const;
};
