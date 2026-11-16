/*
 * ===================================================================
 *  "Kompyuter grafikasi" fanidan amaliy topshiriq
 *  Mavzu: Multfilm qahramoni (politsiya kapitani ayol, qo'lida
 *         kapalak to'ri) rasmini BEZE egri chiziqlari yordamida
 *         chizish va SOHANI BO'YASH algoritmlari bilan rang berish.
 *
 *  Foydalanilgan mavzular (metodichka, 1-10 amaliy mashg'ulotlar):
 *   1-amaliy : graphics.h funksiyalari - initwindow, setbkcolor,
 *              cleardevice, setcolor, putpixel, getpixel, circle,
 *              rectangle, bar, setfillstyle, floodfill, outtextxy,
 *              closegraph
 *   2-amaliy : Tekislikdagi almashtirishlar: masshtablash, ko'chirish
 *              va burish (to'r gardishi burilgan ellips)
 *   5-amaliy : Beze egri chizig'i:
 *              r(t)=(1-t)^3*P1 + 3t(1-t)^2*P2 + 3t^2(1-t)*P3 + t^3*P4
 *   9-amaliy : Brezenxeym algoritmi (kesmaning rastr tasviri),
 *              sohani bo'yash algoritmi (4-bog'lanishli),
 *              kesish (clipping) g'oyasi - faqat kerakli sohada chizish
 *  10-amaliy : Aylana va ellipsning tenglamalari (x-a)^2+(y-b)^2<=r^2
 *
 *  Rasmning barcha koordinatalari asl rasm (514x770 piksel) bo'yicha
 *  olingan, shuning uchun chizilgan rasm asl rasmga mos keladi.
 *
 *  Muhit: Dev C++ + graphics.h (WinBGIm). Linker satri:
 *   -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32
 *  COLOR(r,g,b) - WinBGIm ning RGB rang yaratish makrosi
 * ===================================================================
 */
#include <graphics.h>   // grafik funksiyalar kutubxonasi
#include <conio.h>      // getch() - tugma bosilishini kutish
#include <math.h>       // pow(), cos(), sin(), sqrt()
#include <string.h>     // memset() - massivni tozalash

// -------------------------------------------------------------------
//  OYNA VA RANGLAR
// -------------------------------------------------------------------
const int ENI  = 560;              // oyna eni
const int BOYI = 820;              // oyna balandligi
const int KONTUR = BLACK;          // shakllar chegarasi (kontur) rangi
const int SOYA_CHEGARA = LIGHTMAGENTA; // soya (yorug'-qorong'i) chegarasi
                                   // uchun vaqtinchalik yordamchi rang

// Rasmda ishlatiladigan ranglar (r, g, b) - asl rasmdan olingan
#define SHLYAPA      COLOR(45, 110, 170)   // shlyapa ko'k rangi
#define SHLYAPA_SOYA COLOR(20, 60, 105)    // shlyapaning soyali tomoni
#define TOQ          COLOR(28, 32, 34)     // kozirek, qo'lqop, etik (to'q)
#define SOCH         COLOR(150, 35, 12)    // malla-qizil soch
#define SOCH_TOQ     COLOR(95, 18, 6)      // soch jingalaklari
#define TERI         COLOR(246, 210, 182)  // yuz va bo'yin terisi
#define LAB          COLOR(190, 10, 20)    // qizil lab
#define QOVOQ        COLOR(150, 115, 140)  // ko'z qovog'i (tim)
#define KOZ          COLOR(95, 125, 160)   // ko'z gavhari
#define KITEL        COLOR(35, 68, 112)    // kitel (forma) asosiy rangi
#define KITEL_SOYA   COLOR(20, 38, 68)     // kitelning soyali qismi
#define YENG         COLOR(28, 55, 95)     // chap yeng
#define YENG_SOYA    COLOR(16, 28, 48)     // orqadagi o'ng yeng
#define SHIM         COLOR(20, 42, 70)     // shim (galife)
#define SHIM_YORUG   COLOR(38, 88, 140)    // shimning yorug' tushgan joyi
#define OLTIN        COLOR(205, 185, 45)   // oltin tugma va gerb
#define KAMAR        COLOR(22, 22, 24)     // kamar
#define TEMIR        COLOR(150, 150, 140)  // kamar to'qasi
#define TAYOQ        COLOR(55, 60, 65)     // to'r tayog'i
#define KOYLAK       COLOR(235, 240, 245)  // oq ko'ylak

// -------------------------------------------------------------------
//  2-AMALIY: ALMASHTIRISH MATRITSASI
//      | k  0  0 |
//  M = | 0  k  0 |    [x' y' 1] = [x y 1] * M   (masshtab + ko'chirish)
//      | dx dy 1 |
// -------------------------------------------------------------------
float k  = 1.0;    // masshtab koeffitsiyenti (0.8 - kichikroq, 1.2 - kattaroq)
float dx = 20;     // OX bo'yicha ko'chirish
float dy = 15;     // OY bo'yicha ko'chirish

int TX(float x) { return (int)(x * k + dx + 0.5); }   // x' = k*x + dx
int TY(float y) { return (int)(y * k + dy + 0.5); }   // y' = k*y + dy

int qalam = KONTUR;  // joriy chizish rangi (beze, kesma shu rangda chizadi)

// -------------------------------------------------------------------
//  NUQTA: 2 piksel qalinlikda nuqta qo'yish. Shunda kontur
//  "teshiksiz" bo'ladi va bo'yash tashqariga oqib chiqmaydi.
// -------------------------------------------------------------------
void nuqta(int x, int y, int rang)
{
    putpixel(x, y, rang);
    putpixel(x + 1, y, rang);
}

// -------------------------------------------------------------------
//  9-AMALIY: BREZENXEYM ALGORITMI - kesmani faqat butun sonli
//  amallar bilan chizish (barcha 8 yo'nalish uchun)
// -------------------------------------------------------------------
void brezenxeym(int x1, int y1, int x2, int y2, int rang)
{
    int Dx = abs(x2 - x1), Dy = abs(y2 - y1);   // proyeksiyalar
    int sx = (x1 < x2) ? 1 : -1;                 // x qadami yo'nalishi
    int sy = (y1 < y2) ? 1 : -1;                 // y qadami yo'nalishi
    int d  = Dx - Dy;                            // xatolik qiymati
    while (1) {
        nuqta(x1, y1, rang);
        if (x1 == x2 && y1 == y2) break;         // oxiriga yetdik
        int d2 = 2 * d;
        if (d2 > -Dy) { d -= Dy; x1 += sx; }     // x bo'yicha siljish
        if (d2 <  Dx) { d += Dx; y1 += sy; }     // y bo'yicha siljish
    }
}

// Kesma (rasm koordinatalarida) - almashtirib, Brezenxeym bilan chiziladi
void kesma(float x1, float y1, float x2, float y2)
{
    brezenxeym(TX(x1), TY(y1), TX(x2), TY(y2), qalam);
}

// Qalin chiziq: bir-biriga parallel bir nechta Brezenxeym kesmasi
void qalinChiziq(float x1, float y1, float x2, float y2, int qalinlik, int rang)
{
    for (int i = -qalinlik / 2; i <= qalinlik / 2; i++)
        brezenxeym(TX(x1), TY(y1 + i), TX(x2), TY(y2 + i), rang);
}

// -------------------------------------------------------------------
//  5-AMALIY: BEZE EGRI CHIZIG'I. P1, P4 - boshi va oxiri,
//  P2, P3 - egri chiziq shaklini boshqaruvchi tayanch nuqtalar
// -------------------------------------------------------------------
void beze(float x1, float y1, float x2, float y2,
          float x3, float y3, float x4, float y4)
{
    float X, Y, t;
    for (int i = 0; i <= 1000; i++) {
        t = i / 1000.0;                          // parametr t: 0 dan 1 gacha
        X = pow(1 - t, 3) * x1 + 3 * t * pow(1 - t, 2) * x2
          + 3 * t * t * (1 - t) * x3 + pow(t, 3) * x4;
        Y = pow(1 - t, 3) * y1 + 3 * t * pow(1 - t, 2) * y2
          + 3 * t * t * (1 - t) * y3 + pow(t, 3) * y4;
        nuqta(TX(X), TY(Y), qalam);
    }
}

// -------------------------------------------------------------------
//  2-AMALIY: BURILGAN ELLIPS. Avval ellips nuqtasi topiladi,
//  so'ng u burish matritsasi bilan alfa burchakka buriladi:
//     x' = x*cos(a) - y*sin(a),   y' = x*sin(a) + y*cos(a)
// -------------------------------------------------------------------
void ellips(float xc, float yc, float a, float b, float alfaGradus)
{
    float alfa = alfaGradus * M_PI / 180;        // gradusni radianga o'tkazish
    for (int i = 0; i <= 3000; i++) {
        float t = i * 2 * M_PI / 3000;
        float x = a * cos(t), y = b * sin(t);    // burilmagan ellips nuqtasi
        float xb = x * cos(alfa) - y * sin(alfa);// burish
        float yb = x * sin(alfa) + y * cos(alfa);
        nuqta(TX(xc + xb), TY(yc + yb), qalam);  // markazga ko'chirish
    }
}

// -------------------------------------------------------------------
//  9-AMALIY: SOHANI BO'YASH ALGORITMI (4-bog'lanishli).
//  Boshlang'ich (x,y) nuqtadan boshlab, KONTUR yoki SOYA_CHEGARA
//  rangiga yetguncha barcha qo'shni piksellarni "yangi" rangga
//  bo'yaydi. Metodichkadagi rekursiv algoritm stek massivi
//  bilan yozilgan (katta sohalarda dastur "qulamasligi" uchun).
// -------------------------------------------------------------------
int  stekX[600000], stekY[600000];     // nuqtalar steki
bool tashrif[ENI][BOYI];               // nuqta bo'yalganmi (true/false)

void sohaniBoyash(float xr, float yr, int yangi)
{
    memset(tashrif, 0, sizeof(tashrif)); // belgilarni tozalaymiz
    int n = 0;
    stekX[n] = TX(xr); stekY[n] = TY(yr); n++;   // urug' nuqta
    while (n > 0) {
        n--;
        int x = stekX[n], y = stekY[n];          // stekdan olamiz
        if (x < 0 || y < 0 || x >= ENI || y >= BOYI) continue;
        if (tashrif[x][y]) continue;             // avval bo'yalgan
        int c = getpixel(x, y);                  // nuqta rangi
        if (c == KONTUR || c == SOYA_CHEGARA) continue; // chegara
        putpixel(x, y, yangi);                   // bo'yaymiz
        tashrif[x][y] = true;
        stekX[n] = x - 1; stekY[n] = y; n++;     // chap qo'shni
        stekX[n] = x + 1; stekY[n] = y; n++;     // o'ng qo'shni
        stekX[n] = x; stekY[n] = y - 1; n++;     // yuqori qo'shni
        stekX[n] = x; stekY[n] = y + 1; n++;     // pastki qo'shni
    }
}

// -------------------------------------------------------------------
//  1-AMALIY: KUTUBXONA FUNKSIYASI bilan bo'yash
//  uslub: 1 - to'liq (SOLID_FILL), 8 - katakli (XHATCH_FILL)
// -------------------------------------------------------------------
void boya(float x, float y, int uslub, int rang)
{
    setfillstyle(uslub, rang);
    floodfill(TX(x), TY(y), KONTUR);
}

// -------------------------------------------------------------------
//  9-AMALIY: KESISH G'OYASI. Berilgan to'rtburchak ichida faqat
//  "eski" rangli piksellarni "yangi" rangga almashtiradi.
// -------------------------------------------------------------------
void almashtir(float x1, float y1, float x2, float y2, int eski, int yangi)
{
    for (int y = TY(y1); y <= TY(y2); y++)
        for (int x = TX(x1); x <= TX(x2); x++)
            if (getpixel(x, y) == eski) putpixel(x, y, yangi);
}

// -------------------------------------------------------------------
//  10-AMALIY: DOIRA (ELLIPS) TENGLAMASI. (x-xc)^2/a^2+(y-yc)^2/b^2 <= 1
//  shartini qanoatlantiruvchi nuqtalarni bo'yaydi.
//  eski = -1 bo'lsa hamma nuqta, aks holda faqat "eski" rangli nuqta.
// -------------------------------------------------------------------
void toldirilganEllips(float xc, float yc, float a, float b, int eski, int yangi)
{
    for (float y = yc - b; y <= yc + b; y += 0.5)
        for (float x = xc - a; x <= xc + a; x += 0.5) {
            float q = (x - xc) * (x - xc) / (a * a) + (y - yc) * (y - yc) / (b * b);
            if (q <= 1) {
                int c = getpixel(TX(x), TY(y));
                if (eski == -1 || c == eski) putpixel(TX(x), TY(y), yangi);
            }
        }
}

// Oltin tugma: to'ldirilgan doira + qora aylana (circle)
void tugma(float x, float y, float r)
{
    toldirilganEllips(x, y, r, r, -1, OLTIN);
    setcolor(KONTUR);
    circle(TX(x), TY(y), (int)(r * k));
}

// ===================================================================
//                 1-BOSQICH: KONTURLARNI CHIZISH
// ===================================================================

// ---------------- SHLYAPA (kepi) va GERB -------------------------
void shlyapa()
{
    ellips(189, 30, 59, 6, 0);                   // yuqori qopqoq (ellips)
    kesma(130, 30, 140, 97);                     // chap yon tomoni
    kesma(248, 30, 246, 94);                     // o'ng yon tomoni
    beze(137.5, 80, 170, 84, 215, 84, 246.4, 80);// ko'k qism va kozirek chegarasi
    beze(140, 97, 165, 104, 215, 104, 246, 94);  // kozirek pastki qirrasi
    // Gerb - lilia guli: o'rta yaproq
    beze(190, 33, 184, 44, 185, 56, 190, 64);
    beze(190, 33, 196, 44, 195, 56, 190, 64);
    // chap va o'ng egilgan yaproqlar
    beze(187, 63, 181, 52, 175, 46, 171, 47);
    beze(171, 47, 172, 56, 179, 63, 187, 66);
    beze(193, 63, 199, 52, 205, 46, 209, 47);
    beze(209, 47, 208, 56, 201, 63, 193, 66);
    // pastki ko'ndalang bog'ich va dum
    kesma(182, 64, 198, 64); kesma(182, 64, 182, 68);
    kesma(198, 64, 198, 68); kesma(182, 68, 198, 68);
    beze(186, 68, 186, 73, 194, 73, 194, 68);
}

// ---------------- YUZ, SOCH, KO'Z, LAB, BO'YIN --------------------
void yuz()
{
    // Yuz: chap yonoq -> iyak -> o'ng yonoq (yuqorisi - kozirek)
    beze(140, 97, 138, 140, 160, 175, 181, 177);
    beze(181, 177, 188, 182, 198, 183, 203, 178);
    beze(203, 178, 226, 170, 243, 140, 246, 94);
    // Soch: ikki tomonda 2 tadan "to'p" jingalak
    beze(138, 85, 112, 76, 88, 95, 97, 120);     // chap yuqori to'p
    beze(97, 120, 90, 140, 118, 162, 150.6, 150);// chap pastki to'p
    beze(246.3, 85, 272, 76, 294, 98, 288, 120); // o'ng yuqori to'p
    beze(288, 120, 294, 142, 262, 160, 232.1, 150); // o'ng pastki to'p
    // CHAP KO'Z: yuqori qovoq, pastki qovoq, tim (qovoq ustidagi soya)
    beze(154, 127, 160, 120, 178, 119, 184, 126);
    beze(184, 126, 178, 135, 160, 135, 154, 127);
    beze(154, 127, 158, 112, 180, 111, 184, 126);
    // O'NG KO'Z
    beze(201, 126, 206, 119, 224, 118, 231, 124);
    beze(231, 124, 224, 134, 207, 135, 201, 126);
    beze(201, 126, 205, 111, 227, 110, 231, 124);
    // LABLAR: yuqori lab (2 bo'lak), pastki lab, o'rtadagi chiziq
    beze(172, 152, 180, 147, 186, 147, 191, 151);
    beze(191, 151, 197, 147, 206, 147, 213, 151);
    beze(213, 151, 206, 165, 182, 166, 172, 152);
    beze(172, 152, 185, 157, 200, 157, 213, 151);
    // BO'YIN
    kesma(181, 177, 179, 213);
    kesma(203, 178, 204, 213);
}

// ---------------- YOQA, KO'YLAK, GALSTUK, KITEL -------------------
void kitel()
{
    kesma(179, 213, 204, 213);                   // bo'yin pasti
    kesma(179, 213, 170, 222); kesma(170, 222, 172, 235); // chap yoqa
    kesma(204, 213, 214, 220); kesma(214, 220, 214, 232); // o'ng yoqa
    kesma(172, 235, 185, 277);                   // kitel bortining chap qirrasi
    kesma(214, 232, 185, 277);                   // o'ng qirrasi (V shakl)
    // Galstuk: tugun va pastki qismi
    kesma(186, 214, 196, 214); kesma(196, 214, 194, 222);
    kesma(194, 222, 188, 222); kesma(188, 222, 186, 214);
    kesma(194, 222, 190, 262); kesma(190, 262, 186, 268);
    kesma(186, 268, 184, 260); kesma(184, 260, 188, 222);
    // Yelkalar
    beze(172, 235, 150, 240, 120, 243, 108, 250); // chap yelka
    beze(214, 232, 240, 236, 258, 240, 268, 246); // o'ng yelka
    kesma(268, 246, 280, 252);                    // o'ng yeng yuqorisi
    // Kitelning chap qirrasi (chap qo'l bilan chegara)
    beze(108, 250, 102, 280, 102, 310, 104, 335);
    kesma(104, 335, 106, 342);
    kesma(106, 342, 110, 358);
    // Kitelning o'ng qirrasi (orqadagi o'ng qo'l bilan chegara)
    beze(268, 246, 262, 280, 260, 320, 262, 342);
    kesma(262, 342, 265, 358);
    // KAMAR: yuqori va pastki qirrasi
    beze(106, 342, 150, 334, 215, 334, 262, 342);
    beze(110, 358, 150, 351, 215, 351, 265, 358);
    // Kitel etagi (kamardan pastdagi keng qism)
    beze(89, 386, 82, 405, 80, 430, 82, 452);    // chap qirra
    beze(82, 452, 150, 462, 230, 462, 290, 447); // pastki qirra
    beze(265, 358, 282, 385, 298, 425, 290, 447);// o'ng qirra
}

// ---------------- QO'LLAR ------------------------------------------
void qollar()
{
    // CHAP QO'L: qo'lqop (musht)
    beze(40, 296, 36, 280, 40, 262, 48, 250);
    beze(48, 250, 60, 240, 78, 246, 80, 260);
    beze(80, 260, 80, 275, 72, 290, 62, 298);
    // oq manjet
    kesma(40, 296, 62, 298); kesma(62, 298, 60, 306);
    kesma(60, 306, 37, 304); kesma(37, 304, 40, 296);
    // bilak (pastga tushadi), tirsak va yuqoriga qaytuvchi qism
    beze(37, 304, 34, 335, 40, 378, 62, 393);    // tashqi qirra
    beze(62, 393, 80, 398, 100, 380, 110, 358);  // tirsakdan kitelgacha
    beze(60, 306, 57, 335, 60, 368, 74, 378);    // ichki qirra
    beze(74, 378, 88, 374, 98, 355, 104, 335);
    // O'NG QO'L - orqasida, faqat yengi ko'rinadi
    beze(280, 252, 296, 268, 309, 305, 305, 338);// tashqi qirra
    beze(305, 338, 300, 355, 280, 362, 265, 358);// pastki qirra
}

// ---------------- SHIM (galife) ------------------------------------
void shim()
{
    beze(116, 456, 120, 495, 142, 545, 160, 580); // chap son tashqi
    beze(160, 580, 157, 590, 159, 597, 162, 600); // chap tizza
    kesma(162, 600, 195, 600);                    // chap pochа
    beze(195, 600, 195, 590, 195, 570, 197, 540); // chap ichki
    beze(197, 540, 199, 570, 199, 590, 199, 600); // o'ng ichki
    kesma(199, 600, 224, 600);                    // o'ng pocha
    beze(224, 600, 227, 597, 229, 590, 226, 578); // o'ng tizza
    beze(226, 578, 236, 550, 256, 500, 270, 451); // o'ng son tashqi
}

// ---------------- OYOQLAR (ingichka, poshnali tufli) ---------------
void oyoqlar()
{
    // Chap oyoq
    kesma(181, 600, 183, 700);
    beze(183, 700, 170, 722, 150, 745, 137, 758); // tufli tumshug'i
    beze(137, 758, 160, 750, 176, 740, 184, 733); // tag charm
    kesma(184, 733, 186, 743); kesma(186, 743, 189, 743); // poshna
    kesma(189, 743, 190, 731);
    beze(190, 731, 194, 720, 195, 710, 195, 700);
    kesma(195, 700, 195, 600);
    // O'ng oyoq
    kesma(199, 600, 200, 700);
    beze(200, 700, 200, 710, 201, 720, 205, 731);
    kesma(205, 731, 206, 743); kesma(206, 743, 209, 743); // poshna
    kesma(209, 743, 211, 733);
    beze(211, 733, 222, 740, 238, 750, 253, 759); // tag charm
    beze(253, 759, 240, 745, 218, 722, 209, 700); // tufli tumshug'i
    kesma(209, 700, 213, 600);
}

// ---------------- KAPALAK TO'RI ------------------------------------
void tor()
{
    ellips(391, 182, 102, 17, -5);               // gardish (-5 gradusga burilgan)
    ellips(391, 182, 101, 16, -5);               // gardish qalinligi
    beze(289.4, 190.9, 300, 300, 328, 430, 355, 452); // xaltaning chap tomoni
    beze(355, 452, 400, 440, 470, 280, 492.6, 173.1); // xaltaning o'ng tomoni
}

// ===================================================================
//                    2-BOSQICH: RANG BERISH
// ===================================================================
void rangBerish()
{
    // ---- kutubxona floodfill funksiyasi (1-amaliy) ----
    boya(189, 30, 1, SHLYAPA);     // shlyapa qopqog'i
    boya(160, 55, 1, SHLYAPA);     // shlyapa tanasi
    boya(190, 92, 1, TOQ);         // kozirek
    boya(105, 105, 1, SOCH);       // chap soch
    boya(278, 110, 1, SOCH);       // o'ng soch
    boya(192, 172, 1, TERI);       // yuz
    boya(191, 195, 1, TERI);       // bo'yin
    boya(140, 300, 1, KITEL);      // kitel yuqori qismi
    boya(200, 420, 1, KITEL);      // kitel etagi
    boya(220, 345, 1, KAMAR);      // kamar
    boya(48, 350, 1, YENG);        // chap yeng
    boya(290, 300, 1, YENG_SOYA);  // o'ng yeng (soyada)
    boya(170, 500, 1, SHIM);       // shim
    boya(188, 650, 1, TOQ);        // chap oyoq
    boya(205, 650, 1, TOQ);        // o'ng oyoq
    boya(60, 270, 1, TOQ);         // qo'lqop
    boya(391, 320, 8, DARKGRAY);   // to'r xaltasi - katakli uslub
    boya(391, 180, 8, DARKGRAY);   // gardish ichi

    // ---- o'zimiz yozgan sohani bo'yash algoritmi (9-amaliy) ----
    sohaniBoyash(190, 50, OLTIN);  // gerb: o'rta yaproq
    sohaniBoyash(176, 50, OLTIN);  // chap yaproq
    sohaniBoyash(204, 50, OLTIN);  // o'ng yaproq
    sohaniBoyash(180, 56, OLTIN);  // chap yaproq ichki qismi
    sohaniBoyash(200, 56, OLTIN);  // o'ng yaproq ichki qismi
    sohaniBoyash(190, 66, OLTIN);  // bog'ich
    sohaniBoyash(190, 70, OLTIN);  // dum
    sohaniBoyash(170, 116, QOVOQ); // chap qovoq timi
    sohaniBoyash(216, 115, QOVOQ); // o'ng qovoq timi
    sohaniBoyash(182, 151, LAB);   // yuqori lab chap
    sohaniBoyash(202, 151, LAB);   // yuqori lab o'ng
    sohaniBoyash(192, 161, LAB);   // pastki lab
    sohaniBoyash(196, 218, TOQ);   // galstuk tuguni
    sohaniBoyash(190, 240, TOQ);   // galstuk
    sohaniBoyash(178, 225, KOYLAK);// oq ko'ylak yoqasi
    sohaniBoyash(49, 301, KOYLAK); // oq manjet
}

// ===================================================================
//      3-BOSQICH: SOYA VA YORUG'LIK (hajm berish uchun)
//  SOYA_CHEGARA rangida chiziq chizib, sohani 2 ga bo'lamiz,
//  bir qismini to'qroq rangga bo'yaymiz, so'ng chiziqni o'chiramiz.
// ===================================================================
void soyalar()
{
    qalam = SOYA_CHEGARA;
    beze(224, 33, 227, 50, 228, 68, 229, 85);    // shlyapa soyasi chegarasi
    beze(240, 353, 250, 390, 256, 420, 255, 460);// kitel etagi soyasi
    beze(130, 457, 148, 500, 160, 540, 159, 580);// shim yorug'i
    beze(255, 245, 250, 280, 247, 315, 249, 340);// kitel o'ng qismi soyasi
    qalam = KONTUR;

    sohaniBoyash(238, 55, SHLYAPA_SOYA);
    sohaniBoyash(275, 410, KITEL_SOYA);
    sohaniBoyash(130, 475, SHIM_YORUG);
    sohaniBoyash(258, 300, KITEL_SOYA);

    // chegara chiziqlarini qo'shni rangga almashtiramiz (ko'rinmasin)
    almashtir(222, 30, 232, 88, SOYA_CHEGARA, SHLYAPA_SOYA);
    almashtir(238, 350, 260, 462, SOYA_CHEGARA, KITEL_SOYA);
    almashtir(126, 455, 165, 585, SOYA_CHEGARA, SHIM_YORUG);
    almashtir(244, 243, 258, 342, SOYA_CHEGARA, KITEL_SOYA);
}

// ===================================================================
//                    4-BOSQICH: MAYDA DETALLAR
// ===================================================================
void detallar()
{
    // --- KO'ZLAR: gavhar va qorachiq faqat ko'zning oq qismiga ---
    toldirilganEllips(170, 128, 6.5, 6.5, WHITE, KOZ);   // chap gavhar
    toldirilganEllips(170, 128, 2.8, 2.8, KOZ, KONTUR);   // chap qorachiq
    toldirilganEllips(215, 127, 6.5, 6.5, WHITE, KOZ);   // o'ng gavhar
    toldirilganEllips(215, 127, 2.8, 2.8, KOZ, KONTUR);   // o'ng qorachiq
    putpixel(TX(168), TY(125), WHITE);                    // ko'z yaltirashi
    putpixel(TX(213), TY(124), WHITE);
    // qalin qora kiprik chizig'i (yuqori qovoq)
    beze(153, 126, 160, 119, 178, 118, 185, 125);
    beze(152, 127, 160, 118, 178, 117, 186, 125);
    beze(154, 127, 160, 121, 178, 120, 184, 126);
    beze(200, 125, 206, 118, 224, 117, 232, 123);
    beze(199, 126, 206, 117, 224, 116, 233, 123);
    beze(201, 126, 206, 120, 224, 119, 231, 124);
    // qoshlar - ichkariga egilgan "jahldor" qoshlar
    beze(147, 108, 158, 106, 172, 110, 183, 117);
    beze(147, 107, 158, 105, 172, 109, 183, 116);
    beze(238, 106, 226, 105, 213, 110, 205, 117);
    beze(238, 105, 226, 104, 213, 109, 205, 116);
    // burun va xol
    beze(193, 126, 191, 134, 189, 140, 191, 143);
    beze(186, 143, 190, 147, 195, 147, 198, 142);
    toldirilganEllips(177, 147, 1.5, 1.5, -1, KONTUR);

    // --- SOCH JINGALAKLARI (to'q qizil spirallar) ---
    qalam = SOCH_TOQ;
    beze(130, 92, 110, 86, 96, 100, 112, 112);
    beze(115, 100, 104, 108, 112, 120, 125, 112);
    beze(110, 130, 98, 140, 118, 152, 135, 142);
    beze(255, 92, 275, 86, 288, 100, 272, 112);
    beze(268, 100, 280, 108, 272, 120, 258, 112);
    beze(272, 130, 285, 140, 262, 152, 248, 142);
    qalam = KONTUR;

    // --- SHLYAPA: yon tugmalar ---
    tugma(138, 89, 3);
    tugma(245, 88, 3);

    // --- KO'YLAK yoqasi burmalari ---
    kesma(179, 213, 186, 232);
    kesma(204, 213, 197, 232);

    // --- KO'KRAK TASMASI (o'ng yelkadan kamargacha) ---
    for (int i = -4; i <= 4; i++)
        brezenxeym(TX(252 + i), TY(248), TX(148 + i), TY(336), KAMAR);

    // --- KAMAR TO'QASI (bar va rectangle) ---
    setfillstyle(1, TEMIR);
    bar(TX(155), TY(334), TX(183), TY(360));
    setfillstyle(1, KAMAR);
    bar(TX(160), TY(339), TX(178), TY(355));
    setcolor(KONTUR);
    rectangle(TX(155), TY(334), TX(183), TY(360));

    // --- O'NG YELKADAGI POGON (sariq chiziqli) ---
    setfillstyle(1, KITEL);
    bar(TX(240), TY(240), TX(290), TY(250));
    setfillstyle(1, OLTIN);
    bar(TX(272), TY(240), TX(276), TY(250));
    bar(TX(281), TY(240), TX(285), TY(250));
    setcolor(KONTUR);
    rectangle(TX(240), TY(240), TX(290), TY(250));

    // --- KITEL: bort chizig'i, cho'ntak qopqoqlari, tugmalar, nishon ---
    beze(185, 277, 183, 300, 180, 320, 178, 336);
    beze(176, 358, 175, 390, 173, 420, 172, 458);
    beze(98, 398, 110, 404, 130, 404, 145, 398);
    beze(205, 398, 220, 404, 245, 404, 262, 396);
    tugma(155, 256, 3);
    tugma(210, 254, 3);
    tugma(167, 326, 3);
    tugma(169, 378, 3);
    tugma(122, 404, 3);
    tugma(236, 404, 3);
    // ko'krakdagi nishon (oval: oltin, ichida qizil va oq)
    toldirilganEllips(132, 266, 10, 8, -1, OLTIN);
    toldirilganEllips(132, 266, 6, 4.5, -1, LAB);
    toldirilganEllips(132, 266, 2.5, 2, -1, WHITE);
    qalam = KONTUR;
    ellips(132, 266, 10, 8, 0);

    // --- SHIM burmalari va tizza qaytarmalari ---
    beze(160, 582, 170, 585, 185, 586, 195, 585);
    beze(199, 585, 210, 586, 220, 584, 226, 580);
    beze(150, 500, 160, 530, 175, 550, 185, 560);

    // --- TO'R: qo'shimcha qalin sim ---
    beze(300, 196, 312, 300, 335, 420, 353, 450);

    // --- TAYOQ: qalin chiziq + qora qirralar ---
    qalinChiziq(24, 262, 298, 192, 8, TAYOQ);    // tayoq
    qalinChiziq(22, 266, 80, 251, 12, TAYOQ);    // tutqich (qalinroq)
    kesma(24, 257, 298, 187);                    // yuqori qirra
    kesma(24, 267, 298, 197);                    // pastki qirra
    kesma(22, 260, 22, 272);                     // tayoq uchi
    kesma(22, 260, 80, 245);
    kesma(22, 272, 80, 257);

    // --- QO'LQOP barmoqlari tayoqni o'rab turadi ---
    for (int i = 0; i < 3; i++) {
        float x = 50 + i * 9;
        float y = 266 - (x - 22) * 0.25;         // tayoq chizig'i ustidagi y
        beze(x, y + 7, x - 1, y - 7, x + 9, y - 8, x + 9, y + 5);
        kesma(x, y + 7, x + 9, y + 5);
        sohaniBoyash(x + 4, y, TOQ);
    }
}

// ===================================================================
//                           ASOSIY DASTUR
// ===================================================================
int main()
{
    initwindow(ENI, BOYI);      // grafik oyna
    setbkcolor(WHITE);          // fon - oq
    cleardevice();              // ekranni tozalash

    // 1-bosqich: konturlar (Beze egri chiziqlari va Brezenxeym kesmalari)
    shlyapa();
    yuz();
    kitel();
    qollar();
    shim();
    oyoqlar();
    tor();

    // 2-bosqich: yopiq sohalarni bo'yash
    rangBerish();

    // 3-bosqich: soya va yorug'lik
    soyalar();

    // 4-bosqich: mayda detallar
    detallar();

    setcolor(KONTUR);
    outtextxy(TX(20), TY(785), (char*)"Beze egri chiziqlari va sohani bo'yash algoritmi");

    getch();                    // tugma bosilishini kutish
    closegraph();               // grafik rejimni yopish
    return 0;
}
