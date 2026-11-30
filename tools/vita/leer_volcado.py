# leer_volcado.py - lee un volcado .psp2dmp de la Vita (gzip -> ELF core): por hilo, motivo de parada y registros.
# Uso: python tools/vita/leer_volcado.py <volcado.psp2dmp> [eboot.elf]   (con el ELF traduce pc/lr y la pila)
import gzip, os, re, struct, subprocess, sys

REASONS = {0: "sin excepcion", 0x10002: "parado", 0x30002: "instruccion indefinida", 0x30003: "prefetch abort",
           0x30004: "DATA ABORT (acceso a memoria invalido)", 0x60080: "division por cero"}

def notes_and_loads(d):
    ph, = struct.unpack_from('<I', d, 28); pe, pn = struct.unpack_from('<HH', d, 42)
    notes, loads = {}, []
    for i in range(pn):
        t, o, va, _, fs, _, _, _ = struct.unpack_from('<8I', d, ph + i * pe)
        if t == 1: loads.append((va, o, fs))
        if t != 4: continue
        p = o
        while p + 12 <= o + fs:
            ns, ds, _ = struct.unpack_from('<3I', d, p)
            name = d[p + 12:p + 12 + ns].rstrip(b'\0').decode('latin1'); q = p + 12 + ((ns + 3) & ~3)
            notes[name] = d[q:q + ds]; p = q + ((ds + 3) & ~3)
    return notes, loads

def main():
    d = open(sys.argv[1], 'rb').read()
    if d[:2] == b'\x1f\x8b': d = gzip.decompress(d)
    notes, loads = notes_and_loads(d)
    ti = notes['THREAD_INFO']; tr = notes['THREAD_REG_INFO']
    n, = struct.unpack_from('<I', ti, 4)
    threads = {}
    off = 8
    for _ in range(n):
        size, uid = struct.unpack_from('<2I', ti, off)
        name = ti[off + 8:off + 40].split(b'\0')[0].decode('latin1')
        reason, = struct.unpack_from('<I', ti, off + 0x74); pc, = struct.unpack_from('<I', ti, off + 0x9C)
        threads[uid] = (name, reason, pc); off += size
    n, = struct.unpack_from('<I', tr, 4); off = 8
    regs = {}
    for _ in range(n):
        size, uid = struct.unpack_from('<2I', tr, off)
        regs[uid] = struct.unpack_from('<16I', tr, off + 8); off += size
    elf = sys.argv[2] if len(sys.argv) > 2 else None
    # La consola reubica el ejecutable: base real del segmento de codigo (MODULE_INFO) frente a la de enlace 0x81000000
    mi = notes.get('MODULE_INFO', b''); base = 0x81000000; code_size = 0x900000
    k = mi.find(b'neoscavgame')
    if k >= 0:
        for j in range(k + 12, min(len(mi) - 8, k + 160), 4):
            w, sz = struct.unpack_from('<2I', mi, j)
            if 0x81000000 <= w < 0x82000000 and w & 0xFFF == 0 and 0x100000 < sz < 0x2000000: base, code_size = w, sz; break
    print(f'modulo cargado en {base:#x} (tam {code_size:#x})')
    def sym(a):
        if not elf or not base <= a < base + code_size: return ''
        a = a - base + 0x81000000
        tool = os.path.join(os.environ.get('VITASDK', 'C:/vitasdk'), 'bin', 'arm-vita-eabi-addr2line')
        return subprocess.run([tool, '-f', '-C', '-e', elf, hex(a & ~1)], capture_output=True, text=True).stdout.split('\n')[0][:150]
    for uid, (name, reason, pc) in threads.items():
        print(f"hilo {name:28s} motivo {reason:#x} {REASONS.get(reason, '?')} pc {pc:#010x}")
        if reason and uid in regs:
            r = regs[uid]
            print('   r0-r12:', ' '.join(f'{x:08x}' for x in r[:13]))
            print(f'   sp {r[13]:08x}  lr {r[14]:08x}  pc {r[15]:08x}')
            print('   pc:', sym(r[15])); print('   lr:', sym(r[14]))
            sp = r[13]
            for va, o, fs in loads:   # direcciones de codigo en la pila (pila de llamadas aproximada)
                if va <= sp < va + fs:
                    seen = []
                    for k in range(0, min(6000, va + fs - sp), 4):
                        w, = struct.unpack_from('<I', d, o + sp - va + k)
                        if base <= w < base + code_size and w & 1:
                            s = sym(w)
                            if s and s != '??' and not s.startswith('.') and (not seen or seen[-1] != s): seen.append(s)
                    for s in seen[:30]: print('   pila:', s)
    tty = notes.get('TTY_INFO2', b'')
    print('TTY:', sorted(set(x.decode('latin1') for x in re.findall(rb'[\x20-\x7e]{8,}', tty)))[:8])

main()
