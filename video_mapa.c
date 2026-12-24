/*
 * Ideia 2 - "Mapa que acende": o C desenha o mapa do Brasil (lido de mapa.txt)
 * e cada estado fica mais rosa conforme recebe emendas.
 * Cada quadro e uma imagem PPM; o ffmpeg junta os quadros num video.
 *
 * Compilar:  gcc video_mapa.c -o video_mapa
 * Executar:  ./video_mapa EmendasParlamentares.csv mapa.txt
 * Video:     ffmpeg -framerate 24 -i quadros/q%04d.ppm -pix_fmt yuv420p mapa.mp4
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define LARG 1280
#define ALT  720
#define TAM_LINHA 4096
#define MAX_COLS  40
#define TAM_TEXTO 200
#define ANO_INI   2014
#define N_ANOS    13          /* 2014 ate 2026 */
#define PASSOS    24          /* quadros entre um ano e o seguinte */
#define N_UF      27
#define CEL       7           /* cada letra do mapa vira um quadradinho de 7 pixels */
#define MAPA_X    60          /* onde o mapa comeca na tela */
#define MAPA_Y    110

/* ---------- os estados: nome no CSV, sigla e a letra que o representa no mapa.txt ---------- */
typedef struct {
    char nome[25];
    char sigla[3];
    char letra;
    double pago[N_ANOS];      /* valor pago acumulado ate cada ano */
} Estado;

Estado uf[N_UF] = {
    {"ACRE","AC",'A'}, {"ALAGOAS","AL",'B'}, {"AMAZONAS","AM",'C'}, {"AMAPA","AP",'D'}, {"BAHIA","BA",'E'},
    {"CEARA","CE",'F'}, {"ESPIRITO SANTO","ES",'G'}, {"GOIAS","GO",'H'}, {"MARANHAO","MA",'I'}, {"MINAS GERAIS","MG",'J'},
    {"MATO GROSSO DO SUL","MS",'K'}, {"MATO GROSSO","MT",'L'}, {"PARA","PA",'M'}, {"PARAIBA","PB",'N'}, {"PERNAMBUCO","PE",'O'},
    {"PIAUI","PI",'P'}, {"PARANA","PR",'Q'}, {"RIO DE JANEIRO","RJ",'R'}, {"RIO GRANDE DO NORTE","RN",'S'}, {"RONDONIA","RO",'T'},
    {"RORAIMA","RR",'U'}, {"RIO GRANDE DO SUL","RS",'V'}, {"SANTA CATARINA","SC",'W'}, {"SERGIPE","SE",'X'}, {"SAO PAULO","SP",'Y'},
    {"TOCANTINS","TO",'Z'}, {"DISTRITO FEDERAL","DF",'a'}};

/* ---------- o mapa: um desenho do Brasil feito de letras (mapa.txt) ---------- */
/* cada letra e um pedacinho de um estado; '.' e mar/fora do pais */
char mapa[100][100];
int mapa_linhas = 0;

int ler_mapa(char *caminho) {
    FILE *arq = fopen(caminho, "r");
    if (arq == NULL) { printf("Erro ao abrir %s\n", caminho); return 0; }
    while (mapa_linhas < 100 && fgets(mapa[mapa_linhas], 100, arq) != NULL) mapa_linhas++;
    fclose(arq);
    return 1;
}

/* qual estado essa letra representa? (-1 se for mar) */
int estado_da_letra(char c) {
    for (int e = 0; e < N_UF; e++) if (uf[e].letra == c) return e;
    return -1;
}

/* ---------- imagem: um vetor de pixels RGB ---------- */
unsigned char img[ALT][LARG][3];

/* fonte 5x7: cada letra sao 7 linhas, cada linha e um numero de 5 bits */
char letras[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$,.:-()";
unsigned char fonte[][7] = {
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
 {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},
 {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
 {4,15,20,14,5,30,4},{0,0,0,0,12,4,8},{0,0,0,0,0,12,12},{0,12,12,0,12,12,0},
 {0,0,0,31,0,0,0},{2,4,8,8,8,4,2},{8,4,2,2,2,4,8}};

void pintar(int x, int y, int r, int g, int b) {
    if (x < 0 || y < 0 || x >= LARG || y >= ALT) return;
    img[y][x][0] = r; img[y][x][1] = g; img[y][x][2] = b;
}

void retangulo(int x, int y, int w, int h, int r, int g, int b) {
    for (int i = y; i < y + h; i++)
        for (int j = x; j < x + w; j++) pintar(j, i, r, g, b);
}

/* desenha o texto com a fonte 5x7, cada "bit" vira um quadrado de lado esc */
void escrever(char *texto, int x, int y, int esc, int r, int g, int b) {
    for (int k = 0; texto[k] != '\0'; k++) {
        for (int c = 0; letras[c] != '\0'; c++) {
            if (letras[c] != texto[k]) continue;
            for (int lin = 0; lin < 7; lin++)
                for (int col = 0; col < 5; col++)
                    if (fonte[c][lin] & (16 >> col))
                        retangulo(x + col * esc, y + lin * esc, esc, esc, r, g, b);
        }
        x += 6 * esc;                      /* proxima letra (espaco tambem anda) */
    }
}

void salvar_ppm(int numero) {
    char nome[64];
    sprintf(nome, "quadros/q%04d.ppm", numero);
    FILE *arq = fopen(nome, "wb");
    if (arq == NULL) { printf("Erro ao salvar %s (crie a pasta quadros)\n", nome); exit(1); }
    fprintf(arq, "P6\n%d %d\n255\n", LARG, ALT);   /* cabecalho do PPM */
    fwrite(img, 1, sizeof(img), arq);              /* depois, os pixels */
    fclose(arq);
}

/* ---------- leitura do CSV (mesma ideia do emendas.c) ---------- */
int separar_colunas(char *linha, char colunas[][TAM_TEXTO]) {
    int col = 0, pos = 0, aspas = 0;
    for (int i = 0; linha[i] != '\0'; i++) {
        char c = linha[i];
        if (c == '"') aspas = !aspas;
        else if (c == ';' && !aspas) { colunas[col][pos] = '\0'; col++; pos = 0; if (col == MAX_COLS) return col; }
        else if (c != '\n' && c != '\r' && pos < TAM_TEXTO - 1) colunas[col][pos++] = c;
    }
    colunas[col][pos] = '\0';
    return col + 1;
}

double converter_valor(char *t) {
    double n = 0, casa = 0.1; int virgula = 0;
    for (int i = 0; t[i] != '\0'; i++) {
        if (t[i] == ',') virgula = 1;
        else if (t[i] >= '0' && t[i] <= '9') {
            if (!virgula) n = n * 10 + (t[i] - '0');
            else { n += (t[i] - '0') * casa; casa /= 10; }
        }
    }
    return n;
}

/* tira acento (o arquivo e Latin-1): A com acento vira A, C cedilha vira C... */
void sem_acento(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        unsigned char c = s[i];
        if (c >= 0xC0 && c <= 0xC5) s[i] = 'A';
        else if (c == 0xC7) s[i] = 'C';
        else if (c >= 0xC8 && c <= 0xCB) s[i] = 'E';
        else if (c >= 0xCC && c <= 0xCF) s[i] = 'I';
        else if (c >= 0xD2 && c <= 0xD6) s[i] = 'O';
        else if (c >= 0xD9 && c <= 0xDC) s[i] = 'U';
        else if (c >= 0xE0) s[i] = 'a';    /* minusculas acentuadas (so em "Multiplo" etc.) */
    }
}

int ler_arquivo(char *caminho) {
    FILE *arq = fopen(caminho, "r");
    if (arq == NULL) { printf("Erro ao abrir %s\n", caminho); return 0; }
    char linha[TAM_LINHA];
    static char col[MAX_COLS][TAM_TEXTO];
    if (fgets(linha, TAM_LINHA, arq) == NULL) return 0;    /* pula cabecalho */
    while (fgets(linha, TAM_LINHA, arq) != NULL) {
        if (separar_colunas(linha, col) < 29) continue;
        int ano = (int)converter_valor(col[1]) - ANO_INI;
        if (ano < 0 || ano >= N_ANOS) continue;
        sem_acento(col[11]);
        for (int e = 0; e < N_UF; e++)                      /* acha o estado na tabela */
            if (strcmp(uf[e].nome, col[11]) == 0) uf[e].pago[ano] += converter_valor(col[25]) + converter_valor(col[28]);   /* pago + restos a pagar pagos */
    }
    fclose(arq);
    for (int e = 0; e < N_UF; e++)                          /* vira acumulado */
        for (int a = 1; a < N_ANOS; a++) uf[e].pago[a] += uf[e].pago[a - 1];
    return 1;
}

/* mistura duas cores: f = 0 da a cor "de", f = 1 da a cor "para" */
int misturar(int de, int para, double f) { return de + (int)((para - de) * f); }

void escrever_valor(double v, int x, int y, int esc, int r, int g, int b) {
    char txt[32];
    int decimos = (int)(v / 100000000.0 + 0.5);              /* decimos de bilhao, arredondado */
    if (decimos >= 10) sprintf(txt, "R$ %d,%d BI", decimos / 10, decimos % 10);
    else sprintf(txt, "R$ %d MI", (int)(v / 1000000.0));
    escrever(txt, x, y, esc, r, g, b);
}

/* ---------- um quadro do video ---------- */
void desenhar_quadro(double t, double maior) {   /* t = 0.0 (2014) ate 12.0 (2026) */
    int a = (int)t; double f = t - a;
    if (a >= N_ANOS - 1) { a = N_ANOS - 2; f = 1; }
    f = f * f * (3 - 2 * f);                     /* suaviza o movimento */

    double v[N_UF];                              /* valor de cada estado neste quadro */
    int lider = 0;
    for (int e = 0; e < N_UF; e++) {
        v[e] = uf[e].pago[a] + (uf[e].pago[a + 1] - uf[e].pago[a]) * f;
        if (v[e] > v[lider]) lider = e;
    }

    retangulo(0, 0, LARG, ALT, 24, 16, 30);      /* fundo roxo bem escuro */
    escrever("EMENDAS PARLAMENTARES: O MAPA QUE ACENDE", 40, 28, 3, 255, 255, 255);
    escrever("PAGO (COM RESTOS A PAGAR) ACUMULADO - FONTE: PORTAL DA TRANSPARENCIA", 40, 60, 2, 190, 150, 180);

    /* cada letra do mapa vira um quadradinho com a cor do seu estado */
    int soma_y = 0, qtd = 0;                     /* para achar a altura do meio da PB */
    for (int i = 0; i < mapa_linhas; i++)
        for (int j = 0; mapa[i][j] != '\0'; j++) {
            int e = estado_da_letra(mapa[i][j]);
            if (e == -1) continue;
            double forca = v[e] / maior;         /* 0 = apagado, 1 = o mais aceso */
            int x = MAPA_X + j * CEL, y = MAPA_Y + i * CEL;
            retangulo(x, y, CEL, CEL, misturar(60, 255, forca), misturar(40, 70, forca), misturar(75, 160, forca));
            if (mapa[i][j] == 'N') { soma_y += i; qtd++; }
        }

    /* fronteiras: onde o vizinho e de outro estado, desenha uma linha fina
       (branca se a fronteira for da Paraiba, escura nas outras) */
    for (int i = 0; i < mapa_linhas; i++)
        for (int j = 0; mapa[i][j] != '\0'; j++) {
            char c = mapa[i][j];
            if (estado_da_letra(c) == -1) continue;
            int x = MAPA_X + j * CEL, y = MAPA_Y + i * CEL;
            char dir = mapa[i][j + 1];
            char baixo = (i + 1 < mapa_linhas) ? mapa[i + 1][j] : '.';
            char esq = (j > 0) ? mapa[i][j - 1] : '.';
            char cima = (i > 0) ? mapa[i - 1][j] : '.';
            if (dir != c && (estado_da_letra(dir) != -1 || c == 'N')) {
                int cor = (c == 'N' || dir == 'N') ? 255 : 24;
                retangulo(x + CEL - 1, y, 1, CEL, cor, cor, cor);
            }
            if (baixo != c && (estado_da_letra(baixo) != -1 || c == 'N')) {
                int cor = (c == 'N' || baixo == 'N') ? 255 : 24;
                retangulo(x, y + CEL - 1, CEL, 1, cor, cor, cor);
            }
            if (c == 'N' && esq != c)  retangulo(x, y, 1, CEL, 255, 255, 255);
            if (c == 'N' && cima != c) retangulo(x, y, CEL, 1, 255, 255, 255);
        }
    int pb_y = MAPA_Y + soma_y / qtd * CEL;
    retangulo(MAPA_X + 77 * CEL + 4, pb_y + 3, 18, 2, 255, 255, 255);   /* tracinho ate o "PB" */
    escrever("PB", MAPA_X + 77 * CEL + 26, pb_y - 3, 2, 255, 255, 255);

    char ano[16]; sprintf(ano, "%d", ANO_INI + (int)(t + 0.5));
    escrever(ano, 720, 110, 16, 255, 255, 255);                  /* ano grande */

    escrever("QUEM MAIS RECEBEU:", 720, 260, 2, 190, 150, 180);
    escrever(uf[lider].nome, 720, 290, 3, 255, 255, 255);
    escrever_valor(v[lider], 720, 325, 3, 255, 90, 170);

    escrever("PARAIBA:", 720, 400, 2, 190, 150, 180);
    int pb = estado_da_letra('N'), lugar = 1;   /* lugar = 1 + quantos estados tem mais que a PB */
    for (int e = 0; e < N_UF; e++) if (v[e] > v[pb]) lugar++;
    escrever_valor(v[pb], 720, 430, 3, 255, 90, 170);
    char txt_lugar[32]; sprintf(txt_lugar, "LUGAR: %d DE 27", lugar);
    escrever(txt_lugar, 720, 470, 2, 190, 150, 180);

    escrever("MENOS", 720, 535, 2, 190, 150, 180);               /* legenda */
    for (int i = 0; i < 300; i++)
        retangulo(790 + i, 528, 1, 24, misturar(60, 255, i / 300.0), misturar(40, 70, i / 300.0), misturar(75, 160, i / 300.0));
    escrever("MAIS", 1100, 535, 2, 190, 150, 180);
}

int main(int argc, char *argv[]) {
    char *csv = "EmendasParlamentares.csv", *txt = "mapa.txt";   /* nomes padrao (Code::Blocks) */
    if (argc >= 3) { csv = argv[1]; txt = argv[2]; }             /* ou os que vierem no terminal */
    if (!ler_arquivo(csv) || !ler_mapa(txt)) return 1;
    double maior = 0;                             /* o maior valor de todos (ultimo ano) */
    for (int e = 0; e < N_UF; e++) if (uf[e].pago[N_ANOS - 1] > maior) maior = uf[e].pago[N_ANOS - 1];
    int n = 0;
    for (int a = 0; a < N_ANOS - 1; a++)
        for (int p = 0; p < PASSOS; p++) { desenhar_quadro(a + (double)p / PASSOS, maior); salvar_ppm(n++); }
    for (int p = 0; p < 48; p++) { desenhar_quadro(N_ANOS - 1, maior); salvar_ppm(n++); }
    printf("%d quadros gerados em quadros/\n", n);
    return 0;
}
