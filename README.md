# O mapa que acende

Um programa em C que lê os dados de **emendas parlamentares** do Portal da Transparência e gera, sozinho, um vídeo do mapa do Brasil: cada estado fica mais rosa conforme recebe dinheiro, de 2014 a 2026. A Paraíba aparece com contorno branco.

![Mapa do Brasil acendendo em rosa de 2014 a 2026](mapa-brasil-rosa.gif)

Tudo é feito "na mão", sem biblioteca gráfica: o C separa as colunas do CSV, converte os valores, soma por estado e ano, pinta cada pixel e salva cada quadro como imagem PPM. O ffmpeg só junta os quadros no vídeo.

## Como rodar

1. Baixe `EmendasParlamentares.csv` em [portaldatransparencia.gov.br/download-de-dados/emendas-parlamentares](https://portaldatransparencia.gov.br/download-de-dados/emendas-parlamentares) e coloque na mesma pasta.
2. No terminal:

```
gcc -Wall video_mapa.c -o video_mapa
mkdir quadros
./video_mapa EmendasParlamentares.csv mapa.txt
ffmpeg -framerate 24 -i quadros/q%04d.ppm -pix_fmt yuv420p mapa.mp4
```

Os 336 quadros ocupam quase 1 GB; pode apagar a pasta `quadros` depois.

## Arquivos

- `video_mapa.c`: o programa.
- `mapa.txt`: o Brasil desenhado com letras (cada letra é um estado, ponto é o mar).
- `gera_mapa.py`: script usado uma vez para gerar o `mapa.txt` a partir de um GeoJSON público dos estados.

## Sobre

Trabalho da disciplina de Laboratório de Programação (UFPB, 2026.2), feito em grupo por Ana Roberta, Ana Luisa Vasconcelos e Luiza Lucena.

"Pago" = Valor Pago + Restos a Pagar Pagos, por ano da emenda e UF. Dados: Portal da Transparência. Mapa: brazil-states.geojson (projeto click_that_hood).
