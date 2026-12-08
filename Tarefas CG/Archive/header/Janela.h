#pragma once
#include "Vector3.h"

// Janela de projecao em coordenadas de camera: [xmin,xmax] x [ymin,ymax],
// a distancia focal d do olho ate ela (perspectiva).
// Formato antigo (largura, altura, z): d fica indefinido e e derivado de |eye.z - z|.
class Janela{
    Vector3 janela_;                       // (largura, altura, z) do formato antigo
    float   xmin_, xmax_, ymin_, ymax_;
    float   d_ = 0.f;
    bool    hasD_ = false;
public:
    Janela();
    explicit Janela(const Vector3&);       // formato antigo: largura altura z
    Janela(float d, float xmin, float xmax, float ymin, float ymax);

    Vector3 getJanela()const;
    float xmin()const{return xmin_;}
    float xmax()const{return xmax_;}
    float ymin()const{return ymin_;}
    float ymax()const{return ymax_;}
    float width()const{return xmax_-xmin_;}
    float height()const{return ymax_-ymin_;}
    bool  hasD()const{return hasD_;}
    float d()const{return d_;}
    float z()const{return janela_.z;}

    void setD(float d){d_=d;hasD_=true;}
    void setBounds(float xmin,float xmax,float ymin,float ymax);
    // f<1 diminui a janela (zoom in), f>1 aumenta (zoom out); mantem o centro
    void zoom(float f);
};
