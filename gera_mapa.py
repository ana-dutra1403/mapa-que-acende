# Gera o mapa.txt (o Brasil desenhado com uma letra por estado) a partir de um
# mapa publico em GeoJSON (brazil-states.geojson, projeto click_that_hood).
# Roda uma vez so; o programa em C so le o mapa.txt pronto.
# Uso: python3 gera_mapa.py brazil-states.geojson > mapa.txt
import json, sys

d = json.load(open(sys.argv[1]))
siglas = [f['properties']['sigla'] for f in d['features']]
letra = {s: (chr(ord('A') + i) if i < 26 else 'a') for i, s in enumerate(siglas)}

def dentro(x, y, anel):                      # regra do cruzamento (ray casting)
    c, j = False, len(anel) - 1
    for i in range(len(anel)):
        xi, yi = anel[i]; xj, yj = anel[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            c = not c
        j = i
    return c

poligonos = []
for f in d['features']:
    g = f['geometry']
    partes = g['coordinates'] if g['type'] == 'MultiPolygon' else [g['coordinates']]
    for p in partes:
        poligonos.append((letra[f['properties']['sigla']], p))

PASSO, X0, Y0, COLS, LINHAS = 0.5, -74.0, 5.5, 80, 79   # meio grau por letra
grade = [['.'] * COLS for _ in range(LINHAS)]
for r in range(LINHAS):
    y = Y0 - (r + 0.5) * PASSO
    for c in range(COLS):
        x = X0 + (c + 0.5) * PASSO
        for l, p in poligonos:
            if dentro(x, y, p[0]) and not any(dentro(x, y, h) for h in p[1:]):
                grade[r][c] = l
                break

usadas_l = [i for i in range(LINHAS) if any(ch != '.' for ch in grade[i])]
usadas_c = [j for j in range(COLS) if any(grade[i][j] != '.' for i in range(LINHAS))]
for i in range(min(usadas_l), max(usadas_l) + 1):
    print(''.join(grade[i][min(usadas_c):max(usadas_c) + 1]))
