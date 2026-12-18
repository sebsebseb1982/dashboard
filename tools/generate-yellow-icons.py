#!/usr/bin/env python3
"""Genere include/images/weather-forecast/weather-forecast.icons.yellow.h

Les icones meteo sont des bitmaps 1 bit dessines d'une seule couleur. Ce script en extrait les
elements qui doivent etre jaunes (rayons et disque du soleil, eclairs) sous forme de calques :
chaque calque est dessine en jaune par-dessus l'icone complete.

Usage : python tools/generate-yellow-icons.py [--preview dossier]
"""
import math
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ICONS = os.path.join(ROOT, 'include', 'images', 'weather-forecast')
OUTPUT = os.path.join(ICONS, 'weather-forecast.icons.yellow.h')

# Soleil de "partlycloudy" : son disque est a moitie cache par le nuage, qui est devant. Le nuage est
# un trait de largeur constante ("stroke", en pixels) qui borde son interieur ; tout pixel du dessin
# situe plus loin que ca de l'interieur du nuage, et dans l'anneau du soleil, appartient au soleil.
# La frontiere entre les deux suit ainsi la courbe du nuage, sans coupure droite.
SUN_RING = {
    # clean : ouverture pour effacer les franges ; impossible a 44 px, ou l'arc n'a que 3 pixels d'epaisseur
    150: {'center': (91.5, 64.0), 'r_in': 17.5, 'r_out': 28.5, 'stroke': 8.6, 'clean': True},
    44: {'center': (26.5, 18.5), 'r_in': 4.5, 'r_out': 9.5, 'stroke': 3.6, 'clean': False},
}


# Retouches a la main de l'arc du soleil, la ou il rejoint le trait du nuage : pixels (x, y) a passer en jaune.
# Relevees sur une image retouchee a l'ecran (une case = un pixel), faute de pouvoir les deduire de la geometrie.
SUN_RETOUCHES = {
    150: [(69, 50), (69, 51), (73, 55), (74, 55), (74, 56), (109, 75), (111, 76),
          (114, 78), (115, 78), (116, 78), (115, 79)],
    44: [(20, 14), (32, 21), (33, 22), (34, 22)],
}


def load(path, size):
    text = open(path, encoding='utf-8').read()
    stride = (size + 7) // 8
    icons = {}
    for match in re.finditer(r'const unsigned char (\w+)\[\] PROGMEM = \{(.*?)\};', text, re.S):
        body = re.sub(r'/\*.*?\*/', '', match.group(2), flags=re.S)
        data = [int(value, 16) for value in re.findall(r'0[xX]([0-9A-Fa-f]{2})', body)]
        assert len(data) == stride * size, match.group(1)
        icons[match.group(1)] = [[(data[y * stride + x // 8] >> (7 - x % 8)) & 1 for x in range(size)] for y in range(size)]
    return icons


def components(pixels):
    """Composantes connexes (8 voisins) : renvoie (etiquettes, {etiquette: taille})."""
    size = len(pixels)
    labels = [[0] * size for _ in range(size)]
    sizes = {}
    count = 0
    for y in range(size):
        for x in range(size):
            if not pixels[y][x] or labels[y][x]:
                continue
            count += 1
            labels[y][x] = count
            stack = [(x, y)]
            sizes[count] = 0
            while stack:
                cx, cy = stack.pop()
                sizes[count] += 1
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        nx, ny = cx + dx, cy + dy
                        if 0 <= nx < size and 0 <= ny < size and pixels[ny][nx] and not labels[ny][nx]:
                            labels[ny][nx] = count
                            stack.append((nx, ny))
    return labels, sizes


def layer_from_components(pixels, keep):
    labels, sizes = components(pixels)
    ranked = sorted(sizes, key=sizes.get, reverse=True)
    wanted = keep(ranked)
    return [[1 if labels[y][x] in wanted else 0 for x in range(len(pixels))] for y in range(len(pixels))]


def bolt_layer(pixels):
    # Le nuage est la plus grande forme, l'eclair la deuxieme, les gouttes les suivantes
    return layer_from_components(pixels, lambda ranked: {ranked[1]})


def background_regions(pixels):
    """Regions de fond (4 voisins) : liste de (touche_le_bord, [pixels])."""
    size = len(pixels)
    seen = [[False] * size for _ in range(size)]
    regions = []
    for y in range(size):
        for x in range(size):
            if pixels[y][x] or seen[y][x]:
                continue
            stack = [(x, y)]
            seen[y][x] = True
            cells = []
            touches_border = False
            while stack:
                cx, cy = stack.pop()
                cells.append((cx, cy))
                if cx in (0, size - 1) or cy in (0, size - 1):
                    touches_border = True
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = cx + dx, cy + dy
                    if 0 <= nx < size and 0 <= ny < size and not pixels[ny][nx] and not seen[ny][nx]:
                        seen[ny][nx] = True
                        stack.append((nx, ny))
            regions.append((touches_border, cells))
    return regions


def opening(layer, pixels):
    """Ouverture 3x3 : supprime les franges de 1 a 2 pixels, sans toucher aux traits epais."""
    size = len(layer)

    def neighbours(x, y):
        return [(x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1)]

    eroded = [[1 if layer[y][x] and all(0 <= nx < size and 0 <= ny < size and layer[ny][nx]
                                        for nx, ny in neighbours(x, y)) else 0
               for x in range(size)] for y in range(size)]
    return [[1 if pixels[y][x] and any(0 <= nx < size and 0 <= ny < size and eroded[ny][nx]
                                       for nx, ny in neighbours(x, y)) else 0
             for x in range(size)] for y in range(size)]


def prune_tips(layer, passes=2):
    """Retire les pixels qui ne tiennent au reste que par un seul voisin (4 voisins) : pointes et brins isoles."""
    size = len(layer)
    for _ in range(passes):
        tips = [(x, y) for y in range(size) for x in range(size) if layer[y][x]
                and sum(1 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
                        if 0 <= x + dx < size and 0 <= y + dy < size and layer[y + dy][x + dx]) < 2]
        for x, y in tips:
            layer[y][x] = 0
    return layer


def partlycloudy_layer(pixels, size):
    labels, sizes = components(pixels)
    cloud = max(sizes, key=sizes.get)
    ring = SUN_RING[size]

    # Interieur du nuage : la plus grande region de fond fermee (l'autre est l'interieur du soleil)
    enclosed = [cells for touches_border, cells in background_regions(pixels) if not touches_border]
    interior = set(max(enclosed, key=len))
    inner_edge = [(x, y) for (x, y) in interior
                  if any(0 <= x + dx < size and 0 <= y + dy < size and pixels[y + dy][x + dx]
                         for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))]

    sun_ring = [[0] * size for _ in range(size)]
    for y in range(size):
        for x in range(size):
            if not pixels[y][x] or labels[y][x] != cloud:
                continue
            if not ring['r_in'] <= math.hypot(x - ring['center'][0], y - ring['center'][1]) <= ring['r_out']:
                continue
            if min(math.hypot(x - ex, y - ey) for ex, ey in inner_edge) > ring['stroke']:
                sun_ring[y][x] = 1
    if ring['clean']:
        sun_ring = opening(sun_ring, pixels)
    sun_ring = prune_tips(sun_ring)

    layer = [[0] * size for _ in range(size)]
    for y in range(size):
        for x in range(size):
            if pixels[y][x] and (labels[y][x] != cloud or sun_ring[y][x]):  # rayons : formes isolees
                layer[y][x] = 1
    for x, y in SUN_RETOUCHES[size]:
        assert pixels[y][x], ('retouche hors du dessin', size, x, y)
        layer[y][x] = 1
    return layer


def encode(layer):
    size = len(layer)
    stride = (size + 7) // 8
    data = []
    for y in range(size):
        for byte in range(stride):
            value = 0
            for bit in range(8):
                x = byte * 8 + bit
                value = (value << 1) | (layer[y][x] if x < size else 0)
            data.append(value)
    return data


def format_array(name, data):
    lines = [f'const unsigned char {name}[] PROGMEM = {{']
    for i in range(0, len(data), 16):
        lines.append(','.join(f'0x{value:02X}' for value in data[i:i + 16]) + ',')
    lines.append('};')
    return '\n'.join(lines)


def main():
    arrays = []
    layers = {}
    for size, filename in ((150, 'weather-forecast.icons.150x150.h'), (44, 'weather-forecast.icons.44x44.h')):
        icons = load(os.path.join(ICONS, filename), size)
        layers[size] = {
            'partlycloudy': partlycloudy_layer(icons['partlycloudy'], size),
            'lightning': bolt_layer(icons['lightning']),
            'lightningrainy': bolt_layer(icons['lightningrainy']),
        }
        for name, layer in layers[size].items():
            arrays.append(format_array(f'{name}Yellow{size}', encode(layer)))

    with open(OUTPUT, 'w', encoding='utf-8', newline='\n') as output:
        output.write('// Genere par tools/generate-yellow-icons.py : ne pas modifier a la main.\n')
        output.write('// Calques jaunes des icones meteo, a dessiner par-dessus l\'icone complete.\n')
        output.write('// Le soleil seul ("sunny") est entierement jaune : il n\'a pas besoin de calque.\n')
        output.write('#ifndef WEATHER_FORECAST_ICONS_YELLOW_H\n#define WEATHER_FORECAST_ICONS_YELLOW_H\n\n')
        output.write('\n\n'.join(arrays))
        output.write('\n\n#endif\n')
    print('ecrit', os.path.normpath(OUTPUT))

    if len(sys.argv) > 2 and sys.argv[1] == '--preview':
        from PIL import Image
        folder = sys.argv[2]
        for size, scale in ((150, 2), (44, 6)):
            icons = load(os.path.join(ICONS, 'weather-forecast.icons.%dx%d.h' % (size, size)), size)
            names = ['sunny', 'partlycloudy', 'lightning', 'lightningrainy']
            sheet = Image.new('RGB', (len(names) * (size * scale + 16) + 16, size * scale * 2 + 48), (255, 255, 255))
            for row, background in enumerate(((255, 255, 255), (200, 0, 0))):
                ink = (0, 0, 0) if row == 0 else (255, 255, 255)
                for col, name in enumerate(names):
                    image = Image.new('RGB', (size, size), background)
                    for y in range(size):
                        for x in range(size):
                            if icons[name][y][x]:
                                yellow = name == 'sunny' or layers[size][name][y][x]
                                image.putpixel((x, y), (255, 230, 0) if yellow else ink)
                    sheet.paste(image.resize((size * scale, size * scale), Image.NEAREST),
                                (16 + col * (size * scale + 16), 16 + row * (size * scale + 16)))
            sheet.save(os.path.join(folder, 'preview_%d.png' % size))


if __name__ == '__main__':
    main()
