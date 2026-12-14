#include "PointLight.h"
#include <cmath>
#include <limits>
#include <algorithm>

static const float kPi = 3.14159265358979f;

PointLight::PointLight()
    : type_(LightType::Point), position_(0, 5, 5), direction_(0, -1, 0),
    intensity_(1, 1, 1), cosInner_(1.f), cosOuter_(1.f) {
}

PointLight::PointLight(const Vector3& p, const Color& i)
    : type_(LightType::Point), position_(p), direction_(0, -1, 0),
    intensity_(i), cosInner_(1.f), cosOuter_(1.f) {
}

PointLight PointLight::Directional(const Vector3& travelDir, const Color& i) {
    PointLight l;
    l.type_ = LightType::Directional;
    l.position_ = Vector3(0, 0, 0);
    l.direction_ = travelDir.normalized();
    l.intensity_ = i;
    return l;
}

PointLight PointLight::Spot(const Vector3& pos, const Vector3& axis, const Color& i,
    float outerDeg, float innerDeg) {
    outerDeg = std::min(std::max(outerDeg, 0.1f), 89.9f);
    innerDeg = std::min(std::max(innerDeg, 0.f), outerDeg);
    PointLight l;
    l.type_ = LightType::Spot;
    l.position_ = pos;
    l.direction_ = axis.normalized();
    l.intensity_ = i;
    l.cosOuter_ = std::cos(outerDeg * kPi / 180.f);
    l.cosInner_ = std::cos(innerDeg * kPi / 180.f);
    return l;
}

Vector3 PointLight::directionTo(const Vector3& p)const {
    if (type_ == LightType::Directional) return -direction_;
    return (position_ - p).normalized();
}

float PointLight::distanceTo(const Vector3& p)const {
    if (type_ == LightType::Directional) return std::numeric_limits<float>::infinity();
    return (position_ - p).length();
}

float PointLight::attenuation(const Vector3& p)const {
    if (type_ != LightType::Spot) return 1.f;
    // cos do angulo entre o eixo do spot e a direcao da luz
    float c = direction_.dot(-directionTo(p));
    if (c >= cosInner_) return 1.f;
    if (c <= cosOuter_) return 0.f;
    float t = (c - cosOuter_) / (cosInner_ - cosOuter_); 
    return t * t * (3.f - 2.f * t);          // atenuacao
}

float PointLight::outerDeg()const { return std::acos(std::min(1.f, std::max(-1.f, cosOuter_))) * 180.f / kPi; }
float PointLight::innerDeg()const { return std::acos(std::min(1.f, std::max(-1.f, cosInner_))) * 180.f / kPi; }

void PointLight::setAngles(float outer, float inner) {
    outer = std::min(std::max(outer, 0.1f), 89.9f);
    inner = std::min(std::max(inner, 0.f), outer);
    cosOuter_ = std::cos(outer * kPi / 180.f);
    cosInner_ = std::cos(inner * kPi / 180.f);
}
