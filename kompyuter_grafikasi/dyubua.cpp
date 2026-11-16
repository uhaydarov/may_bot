/*
 * ===================================================================
 *  "Kompyuter grafikasi" fanidan amaliy topshiriq
 *  Mavzu: Multfilm qahramoni (politsiya kapitani ayol, qo'lida to'r)
 *         rasmini BEZE egri chiziqlari yordamida chizish va
 *         SOHANI BO'YASH algoritmlari yordamida rang berish.
 *
 *  Foydalanilgan mavzular (metodichka 1-10 amaliy mashg'ulotlar):
 *   1-amaliy : graphics.h funksiyalari - initwindow, setbkcolor,
 *              cleardevice, setcolor, putpixel, getpixel, line,
 *              circle, ellipse, bar, setfillstyle, floodfill,
 *              outtextxy, closegraph
 *   2-amaliy : Tekislikdagi almashtirishlar - masshtablash va
 *              ko'chirish matritsasi (3x3, bir jinsli koordinatalar)
 *   5-amaliy : Beze egri chizig'i (4 ta tayanch nuqta, parametrik
 *              tenglama  r(t)=(1-t)^3P1+3t(1-t)^2P2+3t^2(1-t)P3+t^3P4)
 *   9-amaliy : Brezenxeym algoritmi (kesmaning rastr tasviri),
 *              sohani bo'yash algoritmi (4-bog'lanishli, chegara
 *              rangi bo'yicha), kesish (clipping) g'oyasi
 *  10-amaliy : Ellips/aylananing parametrik tenglamasi
 *              x = xc + a*cos(t),  y = yc + b*sin(t)
 *
 *  Muhit: Dev C++ + graphics.h (WinBGIm). Linker satri:
 *   -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32
 * ===================================================================
 */
#include <graphics.h>   // grafik funksiyalar kutubxonasi
#include <conio.h>      // getch() - tugma bosilishini kutish
#include <math.h>       // pow(), cos(), sin() funksiyalari

// -------------------------------------------------------------------
//  GLOBAL O'ZGARUVCHILAR
// -------------------------------------------------------------------
const int ENI = 600;        // oyna eni (piksel)
const int BOYI = 860;       // oyna balandligi (piksel)
const int KONTUR = BLACK;   // barcha shakllar chegarasi (kontur) rangi

// 2-amaliy mashg'ulot: almashtirish matritsasi parametrlari
//      | k  0  0 |
//  M = | 0  k  0 |    [x' y' 1] = [x y 1] * M
//      | dx dy 1 |
float k  = 1.0;   // masshtab koeffitsiyenti (1.0 - asl o'lcham)
float dx = 40;    // OX o'qi bo'yicha ko'chirish
float dy = 40;    // OY o'qi bo'yicha ko'chirish

// -------------------------------------------------------------------
//  1. ALMASHTIRISH (2-amaliy): rasm koordinatasini ekran
//     koordinatasiga o'tkazadi (avval masshtab, keyin ko'chirish)
// -------------------------------------------------------------------
int TX(float x) { return (int)(x * k + dx + 0.5); }   // x' = k*x + dx
int TY(float y) { return (int)(y * k + dy + 0.5); }   // y' = k*y + dy

// -------------------------------------------------------------------
//  2. NUQTA QO'YISH: konturni 2 piksel qalinlikda chizadi
//     (yonma-yon 2 ta piksel) - shunda kontur "teshiksiz" bo'ladi
//     va bo'yash algoritmi chegaradan tashqariga chiqib ketmaydi
// -------------------------------------------------------------------
void nuqta(int x, int y, int rang)
{
    putpixel(x, y, rang);       // asosiy piksel
    putpixel(x + 1, y, rang);   // o'ng tomondagi qo'shni piksel
}

// -------------------------------------------------------------------
//  3. BREZENXEYM ALGORITMI (9-amaliy): (x1,y1)-(x2,y2) kesmani
//     faqat butun sonlar yordamida piksellar bilan chizadi.
//     Barcha 8 ta yo'nalish (oktant) uchun umumlashtirilgan.
// -------------------------------------------------------------------
void brezenxeym(int x1, int y1, int x2, int y2, int rang)
{
    int Dx = abs(x2 - x1), Dy = abs(y2 - y1);   // proyeksiyalar uzunligi
    int sx = (x1 < x2) ? 1 : -1;                 // x bo'yicha qadam yo'nalishi
    int sy = (y1 < y2) ? 1 : -1;                 // y bo'yicha qadam yo'nalishi
    int d  = Dx - Dy;                            // xatolik (d) boshlang'ich qiymati
    while (1) {
        nuqta(x1, y1, rang);                     // joriy pikselni chizamiz
        if (x1 == x2 && y1 == y2) break;         // oxirgi nuqtaga yetdik
        int d2 = 2 * d;
        if (d2 > -Dy) { d -= Dy; x1 += sx; }     // x bo'yicha qadam
        if (d2 <  Dx) { d += Dx; y1 += sy; }     // y bo'yicha qadam
    }
}

// Kesma rasm koordinatalarida beriladi, ekranga almashtirib chiziladi
void kesma(float x1, float y1, float x2, float y2)
{
    brezenxeym(TX(x1), TY(y1), TX(x2), TY(y2), KONTUR);
}

// -------------------------------------------------------------------
//  4. BEZE EGRI CHIZIG'I (5-amaliy): P1,P2,P3,P4 tayanch nuqtalar.
//     P1 va P4 - egri chiziq boshi va oxiri, P2, P3 - shaklni
//     belgilovchi (boshqaruvchi) nuqtalar.
//     r(t) = (1-t)^3*P1 + 3t(1-t)^2*P2 + 3t^2(1-t)*P3 + t^3*P4
// -------------------------------------------------------------------
void beze(float x1, float y1, float x2, float y2,
          float x3, float y3, float x4, float y4)
{
    float X, Y, t;
    for (int i = 0; i <= 1000; i++) {            // t ni 0..1 oraliqda 1000 qadam
        t = i / 1000.0;
        X = pow(1 - t, 3) * x1 + 3 * t * pow(1 - t, 2) * x2
          + 3 * t * t * (1 - t) * x3 + pow(t, 3) * x4;
        Y = pow(1 - t, 3) * y1 + 3 * t * pow(1 - t, 2) * y2
          + 3 * t * t * (1 - t) * y3 + pow(t, 3) * y4;
        nuqta(TX(X), TY(Y), KONTUR);             // almashtirib, nuqta qo'yamiz
    }
}

// -------------------------------------------------------------------
//  5. ELLIPS (parametrik tenglama): x = xc + a*cos(t), y = yc + b*sin(t)
//     a - gorizontal yarim o'q, b - vertikal yarim o'q
// -------------------------------------------------------------------
void ellips(float xc, float yc, float a, float b)
{
    for (int i = 0; i <= 2000; i++) {
        float t = i * 2 * M_PI / 2000;           // burchak 0..2*pi
        nuqta(TX(xc + a * cos(t)), TY(yc + b * sin(t)), KONTUR);
    }
}

// -------------------------------------------------------------------
//  6. SOHANI BO'YASH ALGORITMI (9-amaliy): 4-bog'lanishli,
//     chegara rangi (chegara) bilan berilgan sohani "yangi" rang
//     bilan bo'yaydi. Metodichkadagi rekursiv algoritmning
//     o'zi, faqat rekursiya o'rniga STEK massivi ishlatilgan
//     (katta sohada rekursiya stekni to'ldirib yubormasligi uchun).
// -------------------------------------------------------------------
int stekX[400000], stekY[400000];                // nuqtalar steki

void sohaniBoyash(float xr, float yr, int chegara, int yangi)
{
    int n = 0;                                   // stekdagi elementlar soni
    stekX[n] = TX(xr); stekY[n] = TY(yr); n++;   // boshlang'ich (urug') nuqta
    while (n > 0) {
        n--;                                     // stekdan nuqtani olamiz
        int x = stekX[n], y = stekY[n];
        if (x < 0 || y < 0 || x >= ENI || y >= BOYI) continue;   // oynadan tashqari
        int c = getpixel(x, y);                  // nuqta rangini aniqlaymiz
        if (c == chegara || c == yangi) continue;// chegara yoki allaqachon bo'yalgan
        putpixel(x, y, yangi);                   // nuqtani bo'yaymiz
        // 4 ta qo'shni nuqtani stekka qo'shamiz (chap, o'ng, yuqori, past)
        stekX[n] = x - 1; stekY[n] = y; n++;
        stekX[n] = x + 1; stekY[n] = y; n++;
        stekX[n] = x; stekY[n] = y - 1; n++;
        stekX[n] = x; stekY[n] = y + 1; n++;
    }
}

// -------------------------------------------------------------------
//  7. KUTUBXONA BO'YASH FUNKSIYASI (1-amaliy): setfillstyle + floodfill
//     uslub: 1 - to'liq bo'yash, 8 - to'r (katakli) ko'rinishda bo'yash
// -------------------------------------------------------------------
void boya(float x, float y, int uslub, int rang)
{
    setfillstyle(uslub, rang);                   // bo'yash uslubi va rangi
    floodfill(TX(x), TY(y), KONTUR);             // KONTUR rangigacha bo'yash
}

// -------------------------------------------------------------------
//  8. "KESISH" (clipping) g'oyasi (9-amaliy): to'rtburchak ichidagi
//     faqat "eski" rangli piksellarni "yangi" rangga almashtiradi.
//     Masalan kamarni faqat kitel (BLUE) ustiga chizish uchun.
// -------------------------------------------------------------------
void ichidaBoyash(float x1, float y1, float x2, float y2, int eski, int yangi)
{
    for (int y = TY(y1); y <= TY(y2); y++)
        for (int x = TX(x1); x <= TX(x2); x++)
            if (getpixel(x, y) == eski) putpixel(x, y, yangi);
}

// Qalin to'g'ri chiziq (tayoq, kamar tasmasi uchun): bir nechta
// parallel Brezenxeym kesmalaridan iborat
void qalinChiziq(float x1, float y1, float x2, float y2, int qalinlik, int rang)
{
    for (int i = -qalinlik / 2; i <= qalinlik / 2; i++)
        brezenxeym(TX(x1), TY(y1 + i), TX(x2), TY(y2 + i), rang);
}

// ===================================================================
//                    RASM QISMLARINING KONTURLARI
// ===================================================================

// ---------------- SHLYAPA (kepi) ----------------------------------
void shlyapaKontur()
{
    ellips(190, 30, 58, 9);                      // shlyapaning yuqori qopqog'i
    kesma(132, 30, 142, 88);                     // chap yon tomoni
    kesma(248, 30, 240, 88);                     // o'ng yon tomoni
    beze(142, 88, 170, 97, 212, 97, 240, 88);    // shlyapa pastki chizig'i
    beze(142, 88, 160, 110, 220, 110, 240, 88);  // kozirek (soyabon) pastki qirrasi
    // Gerb (oltin nishon - lilia guli): 3 ta yaproq va asos
    beze(190, 40, 182, 50, 185, 60, 190, 64);    // o'rta yaproq chap qismi
    beze(190, 40, 198, 50, 195, 60, 190, 64);    // o'rta yaproq o'ng qismi
    beze(186, 58, 174, 45, 168, 60, 186, 64);    // chap yaproq
    beze(194, 58, 206, 45, 212, 60, 194, 64);    // o'ng yaproq
    kesma(182, 64, 198, 64);                     // gerb asosi
    beze(182, 64, 185, 70, 195, 70, 198, 64);
}

// ---------------- YUZ, SOCH, BO'YIN -------------------------------
void yuzKontur()
{
    // Yuz konturi: chap va o'ng yonoq, iyak (190,192) nuqtada tutashadi
    beze(142, 88, 146, 140, 165, 188, 190, 192); // chap tomon
    beze(190, 192, 215, 188, 236, 140, 240, 88); // o'ng tomon
    // Soch: yuzning ikki yonidagi jingalak sochlar
    beze(142, 88, 95, 78, 80, 170, 158, 158);    // chap soch to'plami
    beze(240, 88, 287, 78, 302, 170, 223, 158);  // o'ng soch to'plami
    // Ko'zlar (bodom shaklida): yuqori va pastki qovoq
    beze(160, 125, 167, 115, 180, 115, 186, 123); // chap ko'z yuqori qovoq
    beze(186, 123, 179, 130, 167, 131, 160, 125); // chap ko'z pastki qovoq
    beze(222, 125, 215, 115, 202, 115, 196, 123); // o'ng ko'z yuqori qovoq
    beze(196, 123, 203, 130, 215, 131, 222, 125); // o'ng ko'z pastki qovoq
    // Lablar: yuqori lab, pastki lab va ular orasidagi chiziq
    beze(174, 158, 182, 150, 200, 150, 208, 157); // yuqori lab
    beze(208, 157, 200, 168, 182, 168, 174, 158); // pastki lab
    beze(174, 158, 186, 161, 198, 161, 208, 157); // lablar orasidagi chiziq
    // Bo'yin
    kesma(179, 187, 178, 212);                   // bo'yinning chap chizig'i
    kesma(203, 187, 204, 212);                   // bo'yinning o'ng chizig'i
}

// ---------------- KITEL (forma), YOQA, BO'YINBOG' -----------------
void tanaKontur()
{
    kesma(178, 212, 204, 212);                   // bo'yin pasti (yoqa chizig'i)
    // Oq ko'ylak ko'rinadigan V-shaklidagi ochiq joy
    kesma(178, 212, 191, 280);
    kesma(204, 212, 191, 280);
    // Bo'yinbog' (galstuk): tugun va pastki qismi
    kesma(187, 214, 195, 214); kesma(195, 214, 194, 222);
    kesma(194, 222, 188, 222); kesma(188, 222, 187, 214);
    kesma(194, 222, 195, 255); kesma(195, 255, 191, 264);
    kesma(191, 264, 187, 255); kesma(187, 255, 188, 222);
    // Yelkalar
    beze(178, 212, 150, 215, 115, 222, 102, 240); // chap yelka
    beze(204, 212, 235, 214, 265, 220, 278, 238); // o'ng yelka
    // Chap yeng va tana orasidagi chok
    beze(102, 240, 112, 260, 116, 285, 110, 300);
    // Kitel yon tomonlari va pastki qismi (keng, yumaloq)
    beze(110, 300, 85, 340, 70, 420, 95, 455);   // chap yon
    beze(95, 455, 150, 476, 240, 476, 295, 452); // kitel etagi
    beze(300, 335, 315, 380, 315, 430, 295, 452);// o'ng yon
}

// ---------------- QO'LLAR ------------------------------------------
void qollarKontur()
{
    // CHAP QO'L (tayoqni ushlab turgan) - yeng
    beze(102, 240, 85, 250, 68, 268, 64, 290);   // yengning yuqori qirrasi
    beze(31, 296, 22, 310, 28, 324, 45, 323);    // tirsak
    beze(45, 323, 70, 320, 95, 305, 110, 300);   // yengning pastki qirrasi
    // Oq manjet (yeng uchi)
    kesma(31, 296, 64, 290);                     // manjet pastki chizig'i
    kesma(32, 282, 62, 276);                     // manjet yuqori chizig'i
    kesma(32, 282, 31, 296);                     // manjet chap tomoni
    kesma(62, 276, 64, 290);                     // manjet o'ng tomoni
    // Qora qo'lqop (musht)
    beze(32, 282, 22, 266, 32, 250, 48, 254);
    beze(48, 254, 64, 256, 70, 268, 62, 276);
    // O'NG QO'L (orqasida) - faqat yengi ko'rinadi
    beze(278, 238, 295, 255, 307, 300, 300, 335);// tashqi qirra
    beze(271, 231, 266, 260, 274, 310, 285, 333);// ichki qirra
    kesma(285, 333, 300, 335);                   // yeng pastki qismi
}

// ---------------- SHIM (galife) ------------------------------------
void shimKontur()
{
    beze(122, 463, 108, 520, 150, 570, 165, 605);// chap oyoq tashqi
    beze(192, 520, 190, 560, 186, 590, 185, 605);// chap oyoq ichki
    kesma(165, 605, 185, 605);                   // chap tizza
    beze(192, 520, 196, 560, 200, 590, 202, 605);// o'ng oyoq ichki
    beze(268, 461, 282, 520, 235, 570, 222, 605);// o'ng oyoq tashqi
    kesma(202, 605, 222, 605);                   // o'ng tizza
}

// ---------------- OYOQLAR (ingichka, qora etik + poshna) -----------
void oyoqlarKontur()
{
    // Chap oyoq: boldir -> tumshug'i o'tkir tufli -> poshna
    kesma(167, 605, 171, 728);
    kesma(171, 728, 134, 760);                   // tufli tumshug'i
    kesma(134, 760, 176, 753);
    kesma(176, 753, 179, 768);                   // ingichka poshna
    kesma(179, 768, 182, 752);
    kesma(182, 752, 181, 728);
    kesma(181, 728, 183, 605);
    // O'ng oyoq (oynadagi aksi kabi, tumshug'i o'ngga)
    kesma(204, 605, 206, 728);
    kesma(206, 728, 205, 752);
    kesma(205, 752, 208, 768);
    kesma(208, 768, 211, 753);
    kesma(211, 753, 250, 760);
    kesma(250, 760, 216, 728);
    kesma(216, 728, 220, 605);
}

// ---------------- KAPALAK TUTADIGAN TO'R ---------------------------
void torKontur()
{
    ellips(392, 182, 100, 16);                   // to'r gardishi (halqa)
    ellips(392, 182, 101, 17);                   // gardish qalinroq bo'lishi uchun
    beze(292, 184, 300, 280, 330, 400, 348, 448);// to'r xaltasi chap tomoni
    beze(348, 448, 380, 400, 470, 270, 492, 184);// to'r xaltasi o'ng tomoni
}

// ===================================================================
//                         RANG BERISH
// ===================================================================
void rangBerish()
{
    // --- Kutubxona floodfill funksiyasi bilan (1-amaliy) ---
    boya(190, 30, 1, BLUE);        // shlyapa qopqog'i
    boya(160, 60, 1, BLUE);        // shlyapa tanasi
    boya(190, 101, 1, BLACK);      // kozirek - qora
    boya(108, 120, 1, BROWN);      // chap soch
    boya(274, 120, 1, BROWN);      // o'ng soch
    boya(150, 380, 1, BLUE);       // kitel
    boya(60, 305, 1, BLUE);        // chap yeng
    boya(288, 300, 1, BLUE);       // o'ng yeng
    boya(192, 490, 1, BLUE);       // shim
    boya(175, 650, 1, BLACK);      // chap oyoq (etik)
    boya(212, 650, 1, BLACK);      // o'ng oyoq (etik)
    boya(392, 300, 8, DARKGRAY);   // to'r xaltasi - katakli (8) uslub
    boya(392, 182, 8, DARKGRAY);   // gardish ichidagi to'r

    // --- O'zimiz yozgan sohani bo'yash algoritmi bilan (9-amaliy) ---
    sohaniBoyash(190, 52, KONTUR, YELLOW);   // gerb o'rta yaproq
    sohaniBoyash(180, 57, KONTUR, YELLOW);   // gerb chap yaproq
    sohaniBoyash(202, 57, KONTUR, YELLOW);   // gerb o'ng yaproq
    sohaniBoyash(190, 67, KONTUR, YELLOW);   // gerb asosi
    sohaniBoyash(191, 155, KONTUR, RED);     // yuqori lab
    sohaniBoyash(191, 164, KONTUR, RED);     // pastki lab
    sohaniBoyash(191, 218, KONTUR, BLACK);   // galstuk tuguni
    sohaniBoyash(191, 240, KONTUR, BLACK);   // galstuk
    sohaniBoyash(48, 266, KONTUR, BLACK);    // qo'lqop
}

// ===================================================================
//                 MAYDA DETALLAR (bo'yashdan keyin)
// ===================================================================
void detallar()
{
    // Ko'z qorachiqlari (kutubxona circle funksiyasi + o'z bo'yashimiz)
    setcolor(BLACK);
    circle(TX(174), TY(123), (int)(5 * k));
    circle(TX(208), TY(123), (int)(5 * k));
    sohaniBoyash(174, 123, BLACK, BLACK);
    sohaniBoyash(208, 123, BLACK, BLACK);
    // Kiprik / qosh: qalin qora qovoq va yuqoriga egilgan qoshlar
    beze(158, 124, 166, 113, 180, 112, 188, 121);
    beze(224, 124, 216, 113, 202, 112, 194, 121);
    beze(156, 108, 165, 100, 178, 101, 187, 108);
    beze(226, 108, 217, 100, 204, 101, 195, 108);
    // Burun
    beze(191, 128, 188, 138, 185, 143, 192, 145);
    // Soch jingalaklari (soch ichidagi spiral chiziqlar)
    beze(130, 100, 110, 100, 105, 120, 125, 122);
    beze(120, 130, 100, 132, 100, 150, 125, 150);
    beze(252, 100, 272, 100, 277, 120, 257, 122);
    beze(262, 130, 282, 132, 282, 150, 257, 150);

    // KAMAR: faqat kitel (BLUE) piksellari ustiga qora rang (kesish g'oyasi)
    ichidaBoyash(60, 338, 320, 356, BLUE, BLACK);
    // Kamar to'qasi (bar - to'ldirilgan to'rtburchak)
    setfillstyle(1, LIGHTGRAY);
    bar(TX(204), TY(333), TX(234), TY(361));
    setfillstyle(1, BLACK);
    bar(TX(210), TY(339), TX(228), TY(355));
    // Ko'krak tasmasi (o'ng yelkadan kamargacha diagonal)
    for (int i = -3; i <= 3; i++)
        brezenxeym(TX(250 + i), TY(222), TX(118 + i), TY(338), BLACK);

    // Tugmalar (sariq): circle + o'z bo'yash algoritmimiz
    float tugmaY[4] = {290, 318, 385, 420};
    for (int i = 0; i < 4; i++) {
        setcolor(BLACK);
        circle(TX(212), TY(tugmaY[i]), (int)(4 * k));
        sohaniBoyash(212, tugmaY[i], BLACK, YELLOW);
    }
    // Ko'krakdagi nishon (badge)
    setcolor(BLACK);
    circle(TX(148), TY(262), (int)(8 * k));
    sohaniBoyash(148, 262, BLACK, YELLOW);
    setcolor(RED);
    circle(TX(148), TY(262), (int)(3 * k));
    // Pogonlar (yelkadagi chiziqlar)
    for (int i = 0; i < 3; i++) {
        brezenxeym(TX(240), TY(218 + i * 3), TX(262), TY(224 + i * 3), YELLOW);
    }
    // Kitel cho'ntaklari qopqoqlari va old qismi chizig'i
    beze(110, 395, 125, 405, 160, 405, 175, 395);
    beze(225, 395, 240, 405, 270, 405, 288, 395);
    beze(197, 280, 200, 330, 198, 420, 195, 470);
    // Shim burmalari
    beze(140, 490, 150, 520, 165, 545, 170, 560);
    beze(245, 490, 235, 520, 220, 545, 212, 560);

    // TAYOQ: qalin to'q kulrang chiziq + qora qirralar (Brezenxeym)
    qalinChiziq(20, 266, 294, 186, 6, DARKGRAY);
    kesma(20, 263, 294, 183);
    kesma(20, 270, 294, 190);
    kesma(20, 263, 20, 270);
    // Qo'lqop barmoqlari tayoq ustida (musht)
    for (int i = 0; i < 3; i++) {
        float x = 30 + i * 10;
        beze(x, 268, x + 2, 256, x + 9, 256, x + 10, 266);
        sohaniBoyash(x + 5, 262, KONTUR, BLACK);
    }
}

// ===================================================================
//                           ASOSIY DASTUR
// ===================================================================
int main()
{
    initwindow(ENI, BOYI);      // 600x860 o'lchamli grafik oyna ochamiz
    setbkcolor(WHITE);          // fon rangi - oq
    cleardevice();              // ekranni fon rangi bilan tozalaymiz

    // 1-bosqich: barcha konturlarni Beze egri chiziqlari va kesmalar bilan chizish
    shlyapaKontur();
    yuzKontur();
    tanaKontur();
    qollarKontur();
    shimKontur();
    oyoqlarKontur();
    torKontur();

    // 2-bosqich: yopiq sohalarni bo'yash
    rangBerish();

    // 3-bosqich: mayda detallar (ko'z, kamar, tugmalar, tayoq)
    detallar();

    // Rasm ostiga yozuv
    setcolor(BLACK);
    outtextxy(TX(60), TY(790), (char*)"Beze egri chiziqlari va sohani bo'yash algoritmi");

    getch();                    // tugma bosilguncha kutamiz
    closegraph();               // grafik rejimni yopamiz
    return 0;
}
