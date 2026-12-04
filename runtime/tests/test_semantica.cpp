// S1: semantica de AS3 que el runtime tiene que respetar. Solo usa runtime/as3rt.h (sin codigo traducido).
// Los valores esperados salen de la especificacion (ECMA-262 3a ed. / AVM2), calculados a mano; los que dependen de
// Flash y no de la especificacion llevan comentario. Compilar y ejecutar: tools/as3cpp/run_semantica.sh
#include <cmath>
#include <cstdio>
#include <set>
#include "as3rt.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); ++fails; } } while (0)
#define CHECK_S(expr, esperado) do { ++checks; std::string _g = (expr); if (_g != (esperado)) { \
    std::printf("FALLO linea %d: %s = \"%s\", esperado \"%s\"\n", __LINE__, #expr, _g.c_str(), esperado); ++fails; } } while (0)

using namespace as3;
static std::string ts(double d) { return numToString(d); }
static std::string tf(double d, int n) { return num_toFixed(d, n).str(); }

int main() {
    // ---- Number -> String (9.8.1): notacion fija entre 1e-6 y 1e21, digitos minimos
    CHECK_S(ts(0), "0");
    CHECK_S(ts(-0.0), "0");
    CHECK_S(ts(1), "1");
    CHECK_S(ts(-5), "-5");
    CHECK_S(ts(0.1), "0.1");
    CHECK_S(ts(0.1 + 0.2), "0.30000000000000004");
    CHECK_S(ts(1.0 / 3), "0.3333333333333333");
    CHECK_S(ts(98.6), "98.6");
    CHECK_S(ts(123456789012.0), "123456789012");
    CHECK_S(ts(1e20), "100000000000000000000");
    CHECK_S(ts(1e21), "1e+21");
    CHECK_S(ts(1.5e21), "1.5e+21");
    CHECK_S(ts(0.000001), "0.000001");
    CHECK_S(ts(0.0000015), "0.0000015");
    CHECK_S(ts(1e-7), "1e-7");
    CHECK_S(ts(-2.5e-7), "-2.5e-7");
    CHECK_S(ts(123.456), "123.456");
    CHECK_S(ts(NaN), "NaN");
    CHECK_S(ts(-Infinity), "-Infinity");
    CHECK_S(ts(4294967295.0), "4294967295");
    CHECK_S(ts(5e-324), "5e-324");

    // ---- toFixed (15.7.4.5): valor binario exacto; empate exacto -> n mayor
    CHECK_S(tf(2.5, 0), "3");          // printf daria "2"
    CHECK_S(tf(0.5, 0), "1");
    CHECK_S(tf(1.5, 0), "2");
    CHECK_S(tf(-2.5, 0), "-3");
    CHECK_S(tf(1.125, 2), "1.13");     // 1.125 es exacto en binario
    CHECK_S(tf(1.005, 2), "1.00");     // 1.005 es 1.00499999...
    CHECK_S(tf(98.6, 1), "98.6");
    CHECK_S(tf(93.96, 1), "94.0");
    CHECK_S(tf(0, 2), "0.00");
    CHECK_S(tf(9.995, 2), "9.99");     // 9.99499999...
    CHECK_S(tf(99.5, 0), "100");
    CHECK_S(tf(12.3456, 3), "12.346");
    CHECK_S(tf(-0.001, 2), "-0.00");
    CHECK_S(tf(1e21, 2), "1e+21");
    CHECK_S(tf(NaN, 2), "NaN");
    CHECK_S(tf(7, 0), "7");

    // ---- String -> Number (9.3.1) y parseFloat/parseInt (15.1.2)
    CHECK(strToNumber("") == 0);
    CHECK(strToNumber("  12  ") == 12);
    CHECK(strToNumber("0x1F") == 31);
    CHECK(strToNumber("1e3") == 1000);
    CHECK(strToNumber("-.5") == -0.5);
    CHECK(std::isnan(strToNumber("12px")));
    CHECK(std::isnan(strToNumber("inf")));       // strtod lo aceptaria
    CHECK(std::isnan(strToNumber("nan")));
    CHECK(std::isnan(strToNumber("0x1.8p1")));   // flotante hexadecimal de C
    CHECK(strToNumber("Infinity") == Infinity);
    CHECK(fn_parseFloat(Any(String("3.25abc"))) == 3.25);
    CHECK(fn_parseFloat(Any(String("  -1.5e2x"))) == -150);
    CHECK(fn_parseFloat(Any(String("1e"))) == 1);
    CHECK(fn_parseFloat(Any(String(".5"))) == 0.5);
    CHECK(std::isnan(fn_parseFloat(Any(String("abc")))));
    CHECK(std::isnan(fn_parseFloat(Any(String("inf")))));
    CHECK(std::isnan(fn_parseFloat(Any(String("0x10")))) == false && fn_parseFloat(Any(String("0x10"))) == 0);
    CHECK(fn_parseFloat(Any(String("-Infinity"))) == -Infinity);
    CHECK(fn_parseInt(String("42abc")) == 42);
    CHECK(fn_parseInt(String("0x1A")) == 26);
    CHECK(fn_parseInt(String("ff"), 16) == 255);
    CHECK(std::isnan(fn_parseInt(String("x"))));

    // ---- Number -> int / uint (9.5, 9.6): truncar y modulo 2^32
    CHECK(toInt(3.9) == 3);
    CHECK(toInt(-3.9) == -3);
    CHECK(toInt(NaN) == 0);
    CHECK(toInt(4294967296.0 + 5) == 5);
    CHECK(toInt(2147483648.0) == -2147483647 - 1);
    CHECK(toUint(-1.0) == 4294967295u);
    CHECK(toInt(Any(String("12.7"))) == 12);

    // ---- Math.round: floor(x + 0.5) (AS3 redondea -2.5 a -2)
    CHECK(Math::round(2.5) == 3);
    CHECK(Math::round(-2.5) == -2);
    CHECK(Math::round(-2.6) == -3);

    // ---- Math.random: [0,1), 53 bits, semilla reproducible
    Math::seedRandom(42);
    double r1 = Math::random(), r2 = Math::random();
    Math::seedRandom(42);
    CHECK(Math::random() == r1 && Math::random() == r2);
    {
        std::set<double> vistos; bool rango = true; double suma = 0;
        for (int i = 0; i < 200000; i++) { double r = Math::random(); rango &= r >= 0 && r < 1; vistos.insert(r); suma += r; }
        CHECK(rango);
        CHECK(vistos.size() > 199990);           // con std::rand() de Windows habria como mucho 32768
        CHECK(std::fabs(suma / 200000 - 0.5) < 0.005);
    }
    Math::seedRandom(7); double s7 = Math::random();
    Math::seedRandom(8); CHECK(Math::random() != s7);

    // ---- String.split
    {
        Array* a = String("").split(String(","));
        CHECK(a->v.size() == 1 && toString(a->v[0]).str() == "");
        Array* b = String("a,,b").split(String(","));
        CHECK(b->v.size() == 3 && toString(b->v[1]).str() == "");
    }

    // ---- Array.sort: por defecto como cadenas; NUMERIC; DESCENDING; undefined al final
    {
        Array* a = arrayOf({Any(10.0), Any(9.0), Any(100.0), Any(1.0)});
        a->sort(Any(), 0);
        CHECK(a->v[0].n == 1 && a->v[1].n == 10 && a->v[2].n == 100 && a->v[3].n == 9);
        a->sort(Any(), Array::NUMERIC);
        CHECK(a->v[0].n == 1 && a->v[1].n == 9 && a->v[2].n == 10 && a->v[3].n == 100);
        a->sort(Any(), Array::NUMERIC | Array::DESCENDING);
        CHECK(a->v[0].n == 100 && a->v[3].n == 1);
        Array* u = arrayOf({Any(), Any(String("b")), Any(String("a"))});
        u->sort(Any(), 0);
        CHECK(toString(u->v[0]).str() == "a" && toString(u->v[1]).str() == "b" && u->v[2].isUndefined());
    }
    // ---- comparador incoherente (FlxHexTile::Randomize): no se sale del vector y conserva los elementos
    {
        Math::seedRandom(1);
        for (int n : {2, 3, 16, 17, 100, 1000}) {
            std::vector<Any> v; for (int i = 0; i < n; i++) v.push_back(Any((double)i));
            Array* a = new Array(); a->v = v;
            Function azar([](const std::vector<Any>&) { return Any(Math::random() > 0.5 ? 1.0 : -1.0); });
            a->sort(Any(azar), 0);
            std::set<double> s; for (auto& x : a->v) s.insert(x.n);
            CHECK((int)a->v.size() == n && (int)s.size() == n && *s.begin() == 0 && *s.rbegin() == n - 1);
        }
    }
    // ---- Array.sortOn sin NUMERIC compara como cadenas (el juego lo hace con m_fPriority, m_fOrder...)
    {
        auto obj = [](double p) { return Any(objectOf({{"p", Any(p)}})); };
        Array* a = arrayOf({obj(10), obj(9), obj(2.5)});
        a->sortOn(Any(String("p")), 0);
        CHECK(toNumber(a->v[0].o->__get("p")) == 10 && toNumber(a->v[1].o->__get("p")) == 2.5);
        a->sortOn(Any(String("p")), Array::NUMERIC);
        CHECK(toNumber(a->v[0].o->__get("p")) == 2.5 && toNumber(a->v[2].o->__get("p")) == 10);
    }

    // ---- Vector.<int>.indexOf convierte el argumento al tipo del vector
    {
        Vector<int32_t>* v = new Vector<int32_t>(); v->v = {5, 0, 7};
        CHECK(v->indexOf(7.9) == 2);   // 7.9 -> int 7
    }

    // ---- Date: cadenas que el juego guarda y vuelve a leer
    {
        Date* d = make<Date>(); d->__construct(String("Sun Sep 14 06:00:00 GMT+0000 2031"));
        CHECK(!std::isnan(d->getTime()));
        Date* e = make<Date>(); e->__construct(Any(d->toString()));
        CHECK(e->getTime() == d->getTime());
        CHECK_S(d->toString().str(), "Sun Sep 14 06:00:00 GMT+0000 2031");
    }

    // ==== S1, segunda parte
    // ---- String(null), toString(base), join con null
    CHECK_S(toString(String()).str(), "null");
    CHECK_S(toString(Any()).str(), "undefined");
    CHECK_S(add(String("a"), String()).str(), "anull");
    CHECK_S(num_toString(255.0, 16).str(), "ff");
    CHECK_S(num_toString(-10.0, 2).str(), "-1010");
    CHECK_S(arrayOf({Any(1.0), Any(nullptr), Any(), Any(String("x"))})->join().str(), "1,,,x");

    // ---- objetos: toString, ToPrimitive en Number(), ==, + y <
    {
        Object* o = new Object();
        CHECK_S(toString(o).str(), "[object Object]");
        CHECK_S(toString(Any(arrayOf({Any(1.0), Any(2.0)}))).str(), "1,2");
        CHECK(toNumber((Object*)nullptr) == 0);            // Number(null)
        CHECK(std::isnan(toNumber(o)));
        CHECK_S(toString(add(Any(o), Any(5.0))).str(), "[object Object]5");
        CHECK(eqAny(Any(o), Any(String("[object Object]"))));
        CHECK(!eqAny(Any(o), Any(new Object())));
        CHECK(eqAny(Any(String("1")), Any(1.0)));
        CHECK(eqAny(Any(true), Any(String("1"))));
        CHECK(!eqAny(Any(nullptr), Any(0.0)));
        CHECK(eqAny(Any(nullptr), Any()));
        CHECK(!eqAny(Any(String("")), Any(nullptr)));
        CHECK(eqAny(Any(String("")), Any(0.0)));
        Array* a5 = arrayOf({Any(5.0)});
        CHECK(eqAny(Any(a5), Any(5.0)));                    // [5] == 5 (su texto es "5")
        CHECK(cmp_lt(Any(String("10")), Any(String("9"))));  // dos cadenas: orden de texto
        CHECK(!cmp_lt(Any(String("10")), Any(9.0)));         // cadena y numero: orden numerico
    }
    // ---- Date como numero
    {
        Date* d1 = make<Date>(); d1->__construct(2031.0, 8.0, 14.0, 6.0, 0.0, 0.0, 0.0);
        Date* d2 = make<Date>(); d2->__construct(2031.0, 8.0, 14.0, 7.0, 0.0, 0.0, 0.0);
        CHECK(toNumber(Any(d1)) == d1->getTime());
        CHECK(toNumber((Object*)d2) - toNumber((Object*)d1) == 3600000);
        CHECK(cmp_lt(Any(d1), Any(d2)));
        CHECK_S(toString(add(Any(d1), Any(1.0))).str(), "Sun Sep 14 06:00:00 GMT+0000 2031" "1");  // fecha + 1 concatena
    }
    // ---- XML: espacios recortados, entidades numericas en UTF-8, comparacion y Number()
    {
        XML* x = make<XML>(String("<r><a n=\"&#233;t&#233;\">  hola  </a><v> 5 </v><e/></r>"));
        XMLList* a = x->child(String("a"));
        CHECK(a->items.size() == 1);
        CHECK_S(a->items[0]->toString().str(), "hola");
        CHECK_S(toString(a->items[0]->attributeValue("n")).str(), "\xC3\xA9t\xC3\xA9");
        CHECK(toNumber(Any(x->child(String("v")))) == 5);
        CHECK(eqAny(Any(a), Any(String("hola"))));          // xml.a == "hola"
        CHECK_S(x->child(String("e"))->toString().str(), "");
        CHECK(x->child(String("nada"))->items.empty());
    }
    // ---- Dictionary: 1 y "1" son la misma clave; objetos por identidad; borrar durante el recorrido
    {
        Dictionary* d = make<Dictionary>();
        d->set(Any(1.0), Any(String("uno")));
        CHECK(toString(d->get(Any(String("1")))).str() == "uno");
        Object* k1 = new Object(); Object* k2 = new Object();
        d->set(Any(k1), Any(10.0)); d->set(Any(k2), Any(20.0));
        CHECK(d->get(Any(k1)).n == 10 && d->get(Any(k2)).n == 20);
        int n = 0; for (auto& k : eachKey(Any(d))) { deleteKey(Any(d), k); n++; }
        CHECK(n == 3 && d->m.empty() && d->order.empty());
    }

    std::printf("%d comprobaciones, %d fallos\n", checks, fails);
    return fails ? 1 : 0;
}
