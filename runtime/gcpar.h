// gcpar.h - marcado del recolector en varios hilos CON EL JUEGO DETENIDO (sin barreras de escritura: nadie modifica el
// grafo mientras se recorre, y los __trace() solo leen). Cada hilo tiene su pila; cuando le sobra trabajo y el fondo
// comun esta vacio, entrega la mitad mas antigua. Se incluye desde as3rt.h, dentro de as3::gc.
#pragma once
// (cabeceras del sistema incluidas por as3rt.h: atomic, pthread.h, unistd.h)

struct Parallel {
    int helpers = 0;                       // hilos ademas del principal (0 = marcado normal)
    void (*onWorkerStart)(int) = nullptr;  // la aplicacion fija aqui nucleo y prioridad
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
    int started = 0;
    uint32_t round = 0;  // protegido por m
    std::vector<Object*> pool;
    std::atomic<size_t> poolSize{0};
    std::atomic<int> idle{0}, done{0}, ready{0};
};
inline Parallel& parallel() { static Parallel p; return p; }

// Toma un lote del fondo comun
inline bool parTake(std::vector<Object*>& local) {
    Parallel& p = parallel();
    pthread_mutex_lock(&p.m);
    size_t n = std::min<size_t>(p.pool.size(), 128);
    if (n) { local.insert(local.end(), p.pool.end() - n, p.pool.end()); p.pool.resize(p.pool.size() - n); }
    p.poolSize.store(p.pool.size());
    pthread_mutex_unlock(&p.m);
    return n != 0;
}
// Recorre hasta que TODOS los participantes se quedan sin trabajo
inline void parDrain(std::vector<Object*>& local, int participants) {
    Parallel& p = parallel();
    for (;;) {
        while (!local.empty()) {
            Object* o = local.back(); local.pop_back();
            o->__trace();
            if (local.size() > 64 && p.poolSize.load(std::memory_order_relaxed) == 0) {
                pthread_mutex_lock(&p.m);
                const size_t half = local.size() / 2;
                p.pool.insert(p.pool.end(), local.begin(), local.begin() + half);
                local.erase(local.begin(), local.begin() + half);
                p.poolSize.store(p.pool.size());
                pthread_mutex_unlock(&p.m);
            }
        }
        if (parTake(local)) continue;
        // Solo entrega trabajo quien no esta ocioso, y vacia el fondo antes de estarlo: si todos estan ociosos, se acabo
        p.idle.fetch_add(1);
        for (;;) {
            if (p.poolSize.load() > 0) {
                p.idle.fetch_sub(1);
                if (parTake(local)) break;
                p.idle.fetch_add(1);
            }
            if (p.idle.load() >= participants) return;
            usleep(20);
        }
    }
}
inline void* parWorker(void* arg) {
    Parallel& p = parallel();
    const int index = (int)(intptr_t)arg;
    if (p.onWorkerStart) p.onWorkerStart(index);
    static const size_t kReserve = 8192;
    std::vector<Object*> local; local.reserve(kReserve);
    {   // registrarse antes de la primera ronda: el principal espera a 'ready'
        char probe;
        gHelperSlots[index].lo = (uintptr_t)&probe - (kStackWindow - 1024);
        gHelperSlots[index].stack = &local;
        p.ready.fetch_add(1);
    }
    uint32_t seen = 0;
    for (;;) {
        pthread_mutex_lock(&p.m);
        while (p.round == seen) pthread_cond_wait(&p.wake, &p.m);
        seen = p.round;
        const int participants = p.started + 1;
        pthread_mutex_unlock(&p.m);
        parDrain(local, participants);
        p.done.fetch_add(1);
    }
    return nullptr;
}
// Marca todo lo alcanzable desde las raices ya apiladas en 'roots'
inline void parMark(std::vector<Object*>& roots) {
    Parallel& p = parallel();
    if (p.helpers > kMaxHelpers) p.helpers = kMaxHelpers;
    while (p.started < p.helpers) {  // los hilos se crean la primera vez y quedan dormidos
        pthread_t th; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 256 * 1024);
        if (pthread_create(&th, &at, parWorker, (void*)(intptr_t)p.started) != 0) { p.helpers = p.started; break; }
        pthread_detach(th); p.started++;
    }
    while (p.ready.load() < p.started) usleep(20);
    pthread_mutex_lock(&p.m);
    p.pool.swap(roots); roots.clear();
    p.poolSize.store(p.pool.size()); p.idle.store(0); p.done.store(0);
    p.round++;
    pthread_cond_broadcast(&p.wake);
    pthread_mutex_unlock(&p.m);
    parDrain(roots, p.started + 1);
    while (p.done.load() < p.started) usleep(20);  // nadie sigue dentro de parDrain antes de la siguiente fase
}
