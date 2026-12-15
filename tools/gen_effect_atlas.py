# Genera el atlas de iconos de efectos de Gatyo (Images/effect_atlas_gatyo.h)
# desde los resource packs de 1.21.111 extraidos en mc/assets: una celda por id
# de efecto de Bedrock (1..36), en el orden de MobEffect::getById.
#
# Uso: python3 -I tools/gen_effect_atlas.py <salida.h> [atlas.png]
import sys, os, re, io
from PIL import Image

A = '/home/gatoo/proyectos/Gatyo/mc/assets/assets/resource_packs'
OUT_H = sys.argv[1]
OUT_PNG = sys.argv[2] if len(sys.argv) > 2 else None
SRC = 18           # los iconos del juego miden 18x18
CELL = SRC * 2     # se agrandan sin filtrar para que no se vean borrosos

# id -> nombre del icono (textures/ui/<icono>_effect.png). Los instantaneos y la
# saturacion no tienen icono: su celda queda vacia y el HUD dibuja un punto.
EFFECTS = {
    1: 'speed', 2: 'slowness', 3: 'haste', 4: 'mining_fatigue', 5: 'strength',
    6: None, 7: None, 8: 'jump_boost', 9: 'nausea', 10: 'regeneration',
    11: 'resistance', 12: 'fire_resistance', 13: 'water_breathing', 14: 'invisibility',
    15: 'blindness', 16: 'night_vision', 17: 'hunger', 18: 'weakness', 19: 'poison',
    20: 'wither', 21: 'health_boost', 22: 'absorption', 23: None, 24: 'levitation',
    25: 'poison', 26: 'conduit_power', 27: 'slow_falling', 28: 'bad_omen',
    29: 'village_hero', 30: 'darkness', 31: 'trial_omen', 32: 'wind_charged',
    33: 'weaving', 34: 'oozing', 35: 'infested', 36: 'raid_omen',
}
COUNT = 37  # celda 0 sin usar, asi la celda es el id

def vkey(name):
    if name == 'vanilla': return (0,)
    m = re.match(r'vanilla_(\d+(?:\.\d+)*)$', name)
    return tuple(int(x) for x in m.group(1).split('.')) if m else None

packs = sorted([p for p in os.listdir(A) if vkey(p)], key=vkey, reverse=True)

def find_icon(name):
    for p in packs:
        path = f'{A}/{p}/textures/ui/{name}_effect.png'
        if os.path.exists(path):
            return path
    return None

cols = 8
rows = (COUNT + cols - 1) // cols
atlas = Image.new('RGBA', (cols * CELL, rows * CELL), (0, 0, 0, 0))
missing = []
for eid, name in EFFECTS.items():
    if not name:
        continue
    path = find_icon(name)
    if not path:
        missing.append(name)
        continue
    im = Image.open(path).convert('RGBA')
    if im.size != (SRC, SRC):
        im = im.resize((SRC, SRC), Image.NEAREST)
    im = im.resize((CELL, CELL), Image.NEAREST)
    atlas.paste(im, ((eid % cols) * CELL, (eid // cols) * CELL))
if missing:
    print('sin icono:', ', '.join(missing))

buf = io.BytesIO()
atlas.save(buf, 'PNG', optimize=True)
png = buf.getvalue()
if OUT_PNG:
    open(OUT_PNG, 'wb').write(png)

with open(OUT_H, 'w') as f:
    f.write('// Atlas de iconos de efectos (resource_packs de 1.21.111): la celda es el id\n')
    f.write('// del efecto. Generado por tools/gen_effect_atlas.py; no editar a mano.\n')
    f.write('#pragma once\n\n')
    f.write(f'static const int kEffectAtlasCell = {CELL};\nstatic const int kEffectAtlasCols = {cols};\nstatic const int kEffectAtlasRows = {rows};\n\n')
    f.write('// ids con icono (los demas se dibujan como un punto del color del efecto)\n')
    has = [eid for eid, n in EFFECTS.items() if n and find_icon(n)]
    mask = 0
    for eid in has:
        mask |= 1 << eid
    f.write(f'static const uint64_t kEffectAtlasHasIcon = 0x{mask:X}ULL;\n\n')
    f.write(f'static const unsigned char kEffectAtlasPng[{len(png)}] = {{\n')
    for i in range(0, len(png), 24):
        f.write('\t' + ','.join(str(b) for b in png[i:i + 24]) + ',\n')
    f.write('};\n')
print(f'{len(png)} bytes, {cols}x{rows} celdas de {CELL}px')
