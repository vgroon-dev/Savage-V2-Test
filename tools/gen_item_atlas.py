# Genera el atlas de iconos de items de Gatyo (Images/item_atlas_gatyo.h) desde
# los resource packs de 1.21.111 extraidos en mc/assets.
#
# Uso: python3 -I tools/gen_item_atlas.py <salida.h> <atlas.png>
#
# item_icons_1.21.111.json es la tabla item -> (icono, frame) de libminecraftpe:
# cada llamada a 0xD36AAA4 (setIconInfo del registro de items) con su nombre
# literal o el de su VanillaItemNames. Los bloques sin icono propio se dibujan
# como cubo isometrico con sus texturas de blocks.json, como en el inventario.
import sys, os, re, glob, json, io
def strip(s):
    out=[];i=0;n=len(s);ins=False
    while i<n:
        c=s[i]
        if ins:
            out.append(c)
            if c=='\\': out.append(s[i+1]); i+=2; continue
            if c=='"': ins=False
            i+=1; continue
        if c=='"': ins=True; out.append(c); i+=1; continue
        if s.startswith('//',i):
            j=s.find('\n',i); i=n if j<0 else j; continue
        if s.startswith('/*',i):
            j=s.find('*/',i+2); i=n if j<0 else j+2; continue
        out.append(c); i+=1
    t=''.join(out)
    return re.sub(r',(\s*[}\]])',r'\1',t)
def load(p):
    if not os.path.exists(p): return None
    s=open(p,encoding='utf-8-sig').read()
    try: return json.loads(strip(s))
    except Exception as e:
        print('JSONFAIL',p,e); return None
from PIL import Image, ImageDraw

A = '/home/gatoo/proyectos/Gatyo/mc/assets/assets'
OUT_H = sys.argv[1]
OUT_PNG = sys.argv[2]
CELL = 32

def vkey(name):
    if name == 'vanilla': return (0,)
    m = re.match(r'vanilla_(\d+(?:\.\d+)*)$', name)
    return tuple(int(x) for x in m.group(1).split('.')) if m else None
packs = sorted([p for p in os.listdir(A + '/resource_packs') if vkey(p)], key=vkey)
bpacks = sorted([p for p in os.listdir(A + '/behavior_packs') if vkey(p)], key=vkey)
newest_first = list(reversed(packs))

items, terrain, blocks = {}, {}, {}
for p in packs:
    for f, dst in (('textures/item_texture.json', items), ('textures/terrain_texture.json', terrain)):
        d = load(f'{A}/resource_packs/{p}/{f}')
        if d: dst.update(d.get('texture_data', {}))
    d = load(f'{A}/resource_packs/{p}/blocks.json')
    if d: blocks.update({k.split(':')[-1]: v for k, v in d.items() if k != 'format_version'})

# item -> (icono, frame), sacado de libminecraftpe (las llamadas a setIconInfo)
reg = {}
for name, icon, frame in json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'item_icons_1.21.111.json'))):
    reg.setdefault(name, (icon, frame))
# items data-driven con minecraft:icon
for p in bpacks:
    for f in glob.glob(f'{A}/behavior_packs/{p}/items/*.json'):
        d = load(f) or {}
        it = d.get('minecraft:item', {})
        ident = it.get('description', {}).get('identifier', '').split(':')[-1]
        ic = it.get('components', {}).get('minecraft:icon')
        if isinstance(ic, dict): ic = ic.get('texture') or ic.get('textures', {}).get('default')
        if ident and isinstance(ic, str) and ident not in reg: reg[ident] = (ic, 0)

ids = set(reg) | set(blocks)
for f in glob.glob(A + '/behavior_packs/*/item_catalog/*.json'):
    def walk(o):
        if isinstance(o, str) and o.startswith('minecraft:') and '.' not in o: ids.add(o[10:].split(':')[0])
        elif isinstance(o, dict): [walk(v) for v in o.values()]
        elif isinstance(o, list): [walk(v) for v in o]
    walk(load(f))

_file_cache = {}
def find_file(path):
    if path in _file_cache: return _file_cache[path]
    res = None
    for p in newest_first:
        for ext in ('.png', '.tga'):
            fp = f'{A}/resource_packs/{p}/{path}{ext}'
            if os.path.exists(fp): res = fp; break
        if res: break
    _file_cache[path] = res
    return res

def open_tex(path):
    fp = find_file(path)
    if not fp: return None
    im = Image.open(fp).convert('RGBA')
    w, h = im.size
    if h > w and h % w == 0: im = im.crop((0, 0, w, w))  # animadas: el primer frame
    if im.size != (16, 16): im = im.resize((16, 16), Image.NEAREST)
    return im

def entry_path(entry, frame):
    t = entry.get('textures') if isinstance(entry, dict) else entry
    if isinstance(t, list):
        t = t[min(max(frame, 0), len(t) - 1)] if t else None
    if isinstance(t, dict): t = t.get('path')
    return t if isinstance(t, str) else None

def item_tex(icon, frame):
    if icon in items:
        p = entry_path(items[icon], frame)
        if p:
            im = open_tex(p)
            if im: return im
    return open_tex('textures/items/' + icon)

def terrain_tex(key, frame=0):
    if key in terrain:
        p = entry_path(terrain[key], frame)
        if p: return open_tex(p)
    return open_tex('textures/blocks/' + key)

def tint(im, rgb):
    px = im.load()
    out = im.copy(); po = out.load()
    for y in range(im.size[1]):
        for x in range(im.size[0]):
            r, g, b, a = px[x, y]
            po[x, y] = (r * rgb[0] // 255, g * rgb[1] // 255, b * rgb[2] // 255, a)
    return out

def grayish(im):
    s = 0; n = 0
    for r, g, b, a in im.get_flattened_data():
        if a > 0: s += max(r, g, b) - min(r, g, b); n += 1
    return n and s / n < 12

FOLIAGE = (0x48, 0xB5, 0x18)
GRASS = (0x7C, 0xBD, 0x6B)
def maybe_tint(name, im):
    if not grayish(im): return im
    if 'leaves' in name or 'vine' in name: return tint(im, FOLIAGE)
    if any(k in name for k in ('grass', 'fern', 'waterlily', 'lily_pad')): return tint(im, GRASS)
    if name.startswith('leather_'): return tint(im, (0xA0, 0x65, 0x40))
    return im

def sprite(im):
    return im.resize((CELL, CELL), Image.NEAREST)

def face(out, tex, origin, U, V, shade):
    # P = O + u/16*U + v/16*V  ->  (u, v) a partir de P
    (ox, oy), (ux, uy), (vx, vy) = origin, U, V
    det = ux * vy - uy * vx
    a, b = vy / det * 16, -vx / det * 16
    d, e = -uy / det * 16, ux / det * 16
    c = -(a * ox + b * oy); f = -(d * ox + e * oy)
    t = tex if shade >= 1 else Image.merge('RGBA', [*(ch.point(lambda v: int(v * shade)) for ch in tex.split()[:3]), tex.split()[3]])
    img = t.transform((CELL, CELL), Image.AFFINE, (a, b, c, d, e, f), Image.NEAREST)
    mask = Image.new('L', (CELL, CELL), 0)
    pts = [origin, (ox + ux, oy + uy), (ox + ux + vx, oy + uy + vy), (ox + vx, oy + vy)]
    ImageDraw.Draw(mask).polygon(pts, fill=255)
    m = Image.composite(img.split()[3], Image.new('L', (CELL, CELL), 0), mask)
    out.paste(img, (0, 0), m)

def cube(top, left, right):
    out = Image.new('RGBA', (CELL, CELL), (0, 0, 0, 0))
    s = CELL / 32
    face(out, left, (1 * s, 8.5 * s), (15 * s, 7.5 * s), (0, 15.5 * s), 0.78)
    face(out, right, (16 * s, 16 * s), (15 * s, -7.5 * s), (0, 15.5 * s), 0.6)
    face(out, top, (1 * s, 8.5 * s), (15 * s, -7.5 * s), (15 * s, 7.5 * s), 1.0)
    return out

FLAT = ('flower', 'poppy', 'dandelion', 'tulip', 'orchid', 'allium', 'bluet', 'daisy', 'cornflower', 'lily_of',
        'rose', 'sapling', 'propagule', 'torch', 'rail', 'ladder', 'vine', 'short_grass', 'tall_grass', 'fern',
        'dead_bush', 'deadbush', 'lever', 'tripwire', 'kelp', 'seagrass', 'coral_fan', 'bamboo', 'chain', 'lantern',
        'iron_bars', 'pane', 'web', 'roots', 'spore_blossom', 'lichen', 'sculk_vein', 'dripstone', 'amethyst_cluster',
        'bud', 'sprouts', 'fungus', 'sweet_berry', 'cave_vines', 'dripleaf', 'frog_spawn', 'petals', 'leaf_litter',
        'wildflowers', 'bush', 'eyeblossom', 'dry_grass', 'sunflower', 'lilac', 'peony', 'pitcher', 'reeds',
        'sugar_cane', 'waterlily', 'lily_pad', 'mushroom', 'redstone_wire', 'cobweb', 'hanging_moss', 'pale_moss_carpet_x')

def block_icon(name):
    b = blocks.get(name)
    if not b:
        # sin entrada: probar una textura con el mismo nombre
        im = terrain_tex(name)
        if not im: return None
        im = maybe_tint(name, im)
        return sprite(im) if any(k in name for k in FLAT) else cube(im, im, im)
    tx = b.get('carried_textures') or b.get('textures')
    if isinstance(tx, str):
        up = left = right = tx
    elif isinstance(tx, dict):
        side = tx.get('side')
        up = tx.get('up') or side
        left = tx.get('south') or side or up
        right = tx.get('east') or side or up
    else:
        return None
    if isinstance(tx, str) and (any(k in name for k in FLAT) or name.endswith('_coral')):
        im = terrain_tex(tx)
        return sprite(maybe_tint(name, im)) if im else None
    ims = [terrain_tex(k) if isinstance(k, str) else None for k in (up, left, right)]
    if not all(ims): return None
    ims = [maybe_tint(name, im) for im in ims]
    return cube(*ims)

# variantes por aux (pociones, flechas con efecto, camas)
POTION_FX = {}
for aux, fx in [((5, 6), 'nightVision'), ((7, 8), 'invisibility'), ((9, 10, 11), 'jump'), ((12, 13), 'fireResistance'),
                ((14, 15, 16), 'moveSpeed'), ((17, 18, 42), 'moveSlowdown'), ((19, 20), 'waterBreathing'),
                ((21, 22), 'heal'), ((23, 24), 'harm'), ((25, 26, 27), 'poison'), ((28, 29, 30), 'regeneration'),
                ((31, 32, 33), 'damageBoost'), ((34, 35), 'weakness'), ((36,), 'wither'), ((37, 38, 39), 'turtleMaster'),
                ((40, 41), 'slowFall')]:
    for a in aux: POTION_FX[a] = fx
ARROW_FX = {'nightVision': 'nightvision', 'invisibility': 'invisibility', 'jump': 'leaping', 'fireResistance': 'fireres',
            'moveSpeed': 'swift', 'moveSlowdown': 'slow', 'waterBreathing': 'waterbreathing', 'heal': 'healing',
            'harm': 'harm', 'poison': 'poison', 'regeneration': 'regen', 'damageBoost': 'strength', 'weakness': 'weakness',
            'wither': 'wither', 'turtleMaster': 'turtlemaster', 'slowFall': 'slowfalling'}

icons = {}  # clave -> Image
def add(key, im):
    if im is not None and key not in icons: icons[key] = im

for base, prefix in (('potion', 'potion_bottle_'), ('splash_potion', 'potion_bottle_splash_'), ('lingering_potion', 'potion_bottle_lingering_')):
    plain = open_tex('textures/items/' + ('potion_bottle_drinkable' if base == 'potion' else prefix[:-1]))
    add(base, sprite(plain) if plain else None)
    for aux in range(0, 47):
        fx = POTION_FX.get(aux)
        im = open_tex('textures/items/' + prefix + fx) if fx else None
        add(f'{base}#{aux}', sprite(im) if im else None)
for aux in range(1, 48):
    fx = POTION_FX.get(aux - 1)
    im = open_tex('textures/items/tipped_arrow_' + ARROW_FX[fx]) if fx else None
    add(f'arrow#{aux}', sprite(im) if im else None)
if 'bed' in items:
    for aux in range(16):
        p = entry_path(items['bed'], aux)
        im = open_tex(p) if p else None
        add(f'bed#{aux}', sprite(im) if im else None)

ALIAS_ITEM = {'beef': 'beef_raw', 'chicken': 'chicken_raw', 'porkchop': 'porkchop_raw', 'cooked_beef': 'beef_cooked',
    'cooked_chicken': 'chicken_cooked', 'cooked_porkchop': 'porkchop_cooked', 'cooked_rabbit': 'rabbit_cooked',
    'golden_carrot': 'carrot_golden', 'baked_potato': 'potato_baked', 'poisonous_potato': 'potato_poisonous',
    'melon_seeds': 'seeds_melon', 'pumpkin_seeds': 'seeds_pumpkin', 'wheat_seeds': 'seeds_wheat',
    'beetroot_seeds': 'seeds_beetroot', 'redstone': 'redstone_dust', 'iron_chain': 'chain', 'sparkler': 'sparkler_red',
    'deadbush': None}
ALIAS_BLOCK = {'grass_block': 'grass', 'sponge': None, 'wet_sponge': None}
CUBE_FILE = {'sponge': 'sponge', 'wet_sponge': 'sponge_wet', 'hardened_clay': 'hardened_clay'}
FLAT_FILE = {'deadbush': 'deadbush', 'cobweb': 'web', 'web': 'web', 'colored_torch_blue': 'torch_blue', 'colored_torch_green': 'torch_green',
    'colored_torch_purple': 'torch_purple', 'colored_torch_red': 'torch_red', 'underwater_torch': 'torch_underwater'}
for c in ('white', 'orange', 'magenta', 'light_blue', 'yellow', 'lime', 'pink', 'gray', 'light_gray', 'cyan', 'purple',
          'blue', 'brown', 'green', 'red', 'black'):
    CUBE_FILE[c + '_terracotta'] = 'hardened_clay_stained_' + ('silver' if c == 'light_gray' else c)

def shield_icon():
    fp = find_file('textures/entity/shield')
    if not fp: return None
    plate = Image.open(fp).convert('RGBA').crop((2, 2, 12, 22))  # frente del escudo (10x20)
    plate = plate.resize((13, 26), Image.NEAREST)
    out = Image.new('RGBA', (CELL, CELL), (0, 0, 0, 0))
    out.paste(plate, ((CELL - 13) // 2, (CELL - 26) // 2))
    return out

def special(name):
    if name == 'shield': return shield_icon()
    if name == 'grass_block':
        top, side = open_tex('textures/blocks/grass_top'), open_tex('textures/blocks/grass_side_carried')
        if top and side: return cube(tint(top, GRASS), side, side)
    if name in ALIAS_ITEM and ALIAS_ITEM[name]:
        im = open_tex('textures/items/' + ALIAS_ITEM[name])
        if im: return sprite(im)
    if name in ALIAS_BLOCK and ALIAS_BLOCK[name]:
        return block_icon(ALIAS_BLOCK[name])
    if name in CUBE_FILE:
        im = open_tex('textures/blocks/' + CUBE_FILE[name])
        if im: return cube(im, im, im)
    if name in FLAT_FILE:
        im = open_tex('textures/blocks/' + FLAT_FILE[name])
        if im: return sprite(im)
    if name.endswith('_spawn_egg'):
        mob = name[:-len('_spawn_egg')]
        for p in ('spawn_eggs/spawn_egg_' + mob, 'egg_' + mob, 'egg_' + mob.replace('_', ''), 'spawn_egg'):
            im = open_tex('textures/items/' + p)
            if im: return sprite(im)
    return None

missing = []
for name in sorted(ids):
    im = special(name)
    if im is None and name in reg:
        icon, frame = reg[name]
        im = item_tex(icon, frame)
        if im is not None: im = sprite(maybe_tint(name, im))
    if im is None: im = block_icon(name)
    if im is None:
        im = item_tex(name, 0)
        if im is not None: im = sprite(maybe_tint(name, im))
    if im is None: missing.append(name); continue
    add(name, im)

# misma imagen -> una sola celda
cells, index_of, keys = [], {}, {}
for key in sorted(icons):
    data = icons[key].tobytes()
    if data not in index_of:
        index_of[data] = len(cells); cells.append(icons[key])
    keys[key] = index_of[data]

cols = 64
rows = (len(cells) + cols - 1) // cols
atlas = Image.new('RGBA', (cols * CELL, rows * CELL), (0, 0, 0, 0))
for i, im in enumerate(cells):
    atlas.paste(im, ((i % cols) * CELL, (i // cols) * CELL))
buf = io.BytesIO(); atlas.save(buf, 'PNG', optimize=True)
png = buf.getvalue()
atlas.save(OUT_PNG)

with open(OUT_H, 'w') as f:
    f.write('// Atlas de iconos de items (resource_packs de 1.21.111): items planos y bloques\n')
    f.write('// en cubo, como en el inventario. Generado desde el APK; no editar a mano.\n')
    f.write('#pragma once\n\n')
    f.write(f'static const int kItemAtlasCell = {CELL};\nstatic const int kItemAtlasCols = {cols};\nstatic const int kItemAtlasRows = {rows};\n\n')
    f.write(f'static const unsigned char kItemAtlasPng[{len(png)}] = {{\n')
    for i in range(0, len(png), 24):
        f.write('\t' + ','.join(str(b) for b in png[i:i + 24]) + ',\n')
    f.write('};\n\n')
    f.write('// nombre del item (o "nombre#aux") -> celda del atlas, ordenado por nombre\n')
    f.write('struct ItemAtlasEntry { const char* name; uint16_t cell; };\n')
    f.write(f'static const ItemAtlasEntry kItemAtlasEntries[{len(keys)}] = {{\n')
    for k in sorted(keys):
        f.write(f'\t{{"{k}", {keys[k]}}},\n')
    f.write('};\n')
print(f'iconos {len(keys)}, celdas {len(cells)}, atlas {atlas.size}, png {len(png)} bytes, sin icono {len(missing)}')
print(' '.join(missing))
