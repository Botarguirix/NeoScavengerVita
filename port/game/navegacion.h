// navegacion.h — la cruceta salta entre las cosas pulsables de la pantalla (botones de Flixel y objetos del juego).
// Solo mueve el cursor del raton: el clic (✕), arrastrar (✕ mantenido + cruceta) y el menu contextual (△) son los del
// juego, asi que no cambia ninguna regla. Si no hay nada en esa direccion, el cursor avanza un paso (mapa, huecos).
#pragma once
#include <cmath>
#include <vector>
#include "all.h"

namespace navegacion {

struct Caja { float x, y, w, h; };  // en pixeles de la ventana
constexpr float kPasoLibre = 48.0f;

// Punto del mundo/pantalla de Flixel -> pixeles de la ventana (inverso de lo que hacen injectMouseMove y Mouse.update)
inline bool aVentana(flash::Stage* st, FlxObject* o, double ancho, double alto, Caja& c) {
    FlxCamera* cam = FlxG::camera;
    if (o->cameras && !o->cameras->v.empty() && o->cameras->v[0].k == as3::Any::Obj)
        if (FlxCamera* suya = dynamic_cast<FlxCamera*>(o->cameras->v[0].o)) cam = suya;
    if (!cam || !o->scrollFactor) return false;
    FlxPoint* p = o->getScreenXY(nullptr, cam);
    const double z = cam->get_zoom();
    double x = cam->x + p->x * z, y = cam->y + p->y * z, w = ancho * z, h = alto * z;
    for (flash::DisplayObject* d = (flash::DisplayObject*)FlxG::_game; d && d != (flash::DisplayObject*)st; d = (flash::DisplayObject*)d->parent) {
        const double sx = d->scaleX ? d->scaleX : 1, sy = d->scaleY ? d->scaleY : 1;
        x = d->x + x * sx; y = d->y + y * sy; w *= sx; h *= sy;
    }
    c = {(float)(x + st->originX()), (float)(y + st->originY()), (float)w, (float)h};
    return true;
}

inline void reunir(flash::Stage* st, FlxBasic* b, std::vector<Caja>& out, int W, int H, int hondo) {
    if (!b || !b->exists || !b->visible || hondo > 24) return;
    auto anadir = [&](FlxObject* o) {
        Caja c;
        if (o->width < 4 || o->height < 4 || !aVentana(st, o, o->width, o->height, c)) return;
        const float mx = c.x + c.w / 2, my = c.y + c.h / 2;
        if (mx < 0 || my < 0 || mx >= W || my >= H || c.w > W * 0.8f) return;  // fuera de pantalla o fondo
        out.push_back(c);
    };
    if (FlxButton* btn = dynamic_cast<FlxButton*>((as3::Object*)b)) { anadir(btn); return; }
    if (ItemInstance* it = dynamic_cast<ItemInstance*>((as3::Object*)b))
        if (it->m_sprIMG && it->m_sprIMG->exists && it->m_sprIMG->visible) anadir(it->m_sprIMG);
    if (FlxGroup* g = dynamic_cast<FlxGroup*>((as3::Object*)b))
        if (g->members)
            for (size_t i = 0; i < g->members->v.size(); i++) {
                const as3::Any& a = g->members->v[i];
                if (a.k == as3::Any::Obj) reunir(st, dynamic_cast<FlxBasic*>(a.o), out, W, H, hondo + 1);
            }
}

// dx, dy: direccion pulsada (uno de los dos es 0). Mueve (cx, cy) al mejor destino.
inline void saltar(flash::Stage* st, int dx, int dy, float& cx, float& cy, int W, int H) {
    std::vector<Caja> cajas;
    FlxState* estado = FlxG::get_state();
    reunir(st, (FlxBasic*)estado, cajas, W, H, 0);
    const Caja* mejor = nullptr;
    float puntos = 1e9f;
    for (const Caja& c : cajas) {
        const float ex = c.x + c.w / 2 - cx, ey = c.y + c.h / 2 - cy;
        const float delante = ex * dx + ey * dy, lado = std::fabs(ex * dy) + std::fabs(ey * dx);
        if (delante < 6 || lado > delante * 2.2f + 12) continue;
        const float p = delante + 2 * lado;
        if (p < puntos) { puntos = p; mejor = &c; }
    }
    if (mejor) { cx = mejor->x + mejor->w / 2; cy = mejor->y + mejor->h / 2; }
    else { cx += dx * kPasoLibre; cy += dy * kPasoLibre; }
    cx = std::max(0.0f, std::min((float)W - 1, cx));
    cy = std::max(0.0f, std::min((float)H - 1, cy));
    flash::injectMouseMove(st, cx, cy);
    platform::logf("[nav] %s: %u destinos -> %s (%.0f,%.0f)\n",
                   dx < 0 ? "izquierda" : dx > 0 ? "derecha" : dy < 0 ? "arriba" : "abajo", (unsigned)cajas.size(),
                   mejor ? "salto" : "paso", cx, cy);
}

}  // namespace navegacion
