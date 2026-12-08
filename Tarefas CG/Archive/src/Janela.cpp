#include "Janela.h"
#include <cmath>

Janela::Janela():Janela(Vector3(1.f,1.f,-1.f)){}

Janela::Janela(const Vector3&j):janela_(j),
    xmin_(-j.x/2.f),xmax_(j.x/2.f),ymin_(-j.y/2.f),ymax_(j.y/2.f){}

Janela::Janela(float d,float xmin,float xmax,float ymin,float ymax)
    :janela_(xmax-xmin,ymax-ymin,-d),xmin_(xmin),xmax_(xmax),ymin_(ymin),ymax_(ymax),d_(d),hasD_(true){}

Vector3 Janela::getJanela()const{
    return Vector3(width(),height(),janela_.z);
}

void Janela::setBounds(float xmin,float xmax,float ymin,float ymax){
    xmin_=xmin;xmax_=xmax;ymin_=ymin;ymax_=ymax;
}

void Janela::zoom(float f){
    float cx=(xmin_+xmax_)/2.f,cy=(ymin_+ymax_)/2.f;
    float hw=width()/2.f*f,hh=height()/2.f*f;
    xmin_=cx-hw;xmax_=cx+hw;ymin_=cy-hh;ymax_=cy+hh;
}
