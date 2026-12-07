#include "rendering/placeholders.h"
#include "rendering/palette.h"
#include "rendering/sprite_config.h"

#define GW 128
#define GH 176

static const Color PANTS[4] = {
    { 86, 98, 150, 255 }, { 96, 130, 84, 255 }, { 140, 100, 70, 255 }, { 150, 86, 110, 255 }
};
static const Color BEARDS[4] = {
    { 240, 236, 226, 255 }, { 200, 200, 196, 255 }, { 170, 130, 90, 255 }, { 240, 236, 226, 255 }
};

Image placeholder_snail_image(Color shell)
{
    const int W = 40, H = 28;
    Image img = GenImageColor(W, H, BLANK);
    Color body = { 226, 208, 160, 255 };
    ImageDrawRectangle(&img, 3, 19, 32, 6, body);
    ImageDrawCircle(&img, 35, 21, 4, body);
    ImageDrawLine(&img, 36, 18, 38, 12, body);
    ImageDrawLine(&img, 33, 18, 33, 11, body);
    ImageDrawCircle(&img, 18, 12, 11, shell);
    ImageDrawCircle(&img, 18, 12, 7, pal_shade(shell, 0.78f));
    ImageDrawCircle(&img, 18, 12, 3, pal_shade(shell, 1.12f));
    ImageDrawPixel(&img, 38, 11, (Color){ 30, 30, 30, 255 });
    ImageResizeNN(&img, W * 4, H * 4);
    return img;
}

static void arm(Image *img, float x0, float y0, float x1, float y1, int thick)
{
    Color key = { DUENDE_CLAVE_R, DUENDE_CLAVE_G, DUENDE_CLAVE_B, 255 };
    Color skin = { 232, 190, 150, 255 };
    ImageDrawLineEx(img, (Vector2){ x0, y0 }, (Vector2){ x1, y1 }, thick, key);
    ImageDrawCircleV(img, (Vector2){ x1, y1 }, thick / 2 + 2, skin);
}

Image placeholder_gnome_image(int kind, int pose, int variante)
{
    Image img = GenImageColor(GW, GH, BLANK);
    Color key   = { DUENDE_CLAVE_R, DUENDE_CLAVE_G, DUENDE_CLAVE_B, 255 };
    Color skin  = { 232, 190, 150, 255 };
    Color shoes = { 70, 48, 36, 255 };
    Color hat   = { 196, 52, 40, 255 };
    Color dark  = { 40, 30, 28, 255 };
    Color pants = PANTS[variante & 3];
    Color beard = BEARDS[variante & 3];
    const int cx = GW / 2;
    int lift = 0, head_dy = 0;
    int smile = 1;   /* 1 sonrisa, 0 recta, -1 triste */

    /* "de pie" (gradas 2) es mas alto: piernas mas largas */
    if (kind == PH_GRADAS && pose == 2) lift = 14;
    if (kind == PH_CARRERA && pose == 3) { head_dy = 8; smile = -1; }
    if (kind == PH_CARRERA && pose == 2) smile = 1;
    if (kind == PH_GRADAS && pose == 1) smile = 0;

    /* piernas y zapatos */
    ImageDrawRectangle(&img, cx - 24, GH - 58 - lift, 48, 44 + lift, pants);
    ImageDrawRectangle(&img, cx - 28, GH - 14, 22, 10, shoes);
    ImageDrawRectangle(&img, cx + 6, GH - 14, 22, 10, shoes);
    /* torso: COLOR CLAVE */
    ImageDrawRectangle(&img, cx - 27, GH - 106 - lift, 54, 50, key);
    ImageDrawRectangle(&img, cx - 27, GH - 60 - lift, 54, 5, dark);   /* cinturon */

    /* brazos segun pose */
    {
        float sy = (float)(GH - 98 - lift);
        if (kind == PH_GRADAS) {
            switch (pose) {
            case 0:  arm(&img, cx - 28, sy, cx - 36, sy + 36, 12); arm(&img, cx + 28, sy, cx + 36, sy + 36, 12); break;
            case 1:  arm(&img, cx - 28, sy, cx - 16, sy - 6, 12);  arm(&img, cx + 28, sy, cx + 16, sy - 6, 12);  break;
            case 2:  arm(&img, cx - 28, sy, cx - 44, sy - 36, 12); arm(&img, cx + 28, sy, cx + 44, sy - 36, 12); break;
            case 3:  arm(&img, cx - 28, sy, cx - 34, sy + 12, 12); arm(&img, cx + 28, sy, cx + 34, sy + 12, 12); break;
            default: arm(&img, cx - 28, sy, cx - 4, sy + 16, 12);  arm(&img, cx + 28, sy, cx + 4, sy + 16, 12);  break;
            }
        } else {
            switch (pose) {
            case 0:  arm(&img, cx - 28, sy, cx - 12, sy - 18, 12); arm(&img, cx + 28, sy, cx + 38, sy + 24, 12);
                     ImageDrawRectangle(&img, cx + 32, sy + 20, 20, 14, dark); break;            /* pizarra */
            case 1:  arm(&img, cx - 28, sy, cx - 36, sy + 30, 12); arm(&img, cx + 28, sy, cx + 52, sy - 22, 12);
                     ImageDrawRectangle(&img, cx + 50, sy - 36, 14, 14, WHITE);
                     ImageDrawCircle(&img, cx + 57, (int)sy - 29, 2, dark); break;               /* dado */
            case 2:  arm(&img, cx - 28, sy, cx - 46, sy - 32, 12); arm(&img, cx + 28, sy, cx + 46, sy - 32, 12); break;
            default: arm(&img, cx - 28, sy, cx - 34, sy + 38, 12); arm(&img, cx + 28, sy, cx + 34, sy + 38, 12); break;
            }
        }
    }

    /* barba, cabeza, rasgos y gorro */
    ImageDrawTriangle(&img, (Vector2){ (float)(cx - 22), (float)(GH - 122 - lift + head_dy) },
                            (Vector2){ (float)(cx + 22), (float)(GH - 122 - lift + head_dy) },
                            (Vector2){ (float)cx, (float)(GH - 76 - lift + head_dy) }, beard);
    ImageDrawCircle(&img, cx, GH - 124 - lift + head_dy, 22, skin);
    ImageDrawTriangle(&img, (Vector2){ (float)(cx - 22), (float)(GH - 114 - lift + head_dy) },
                            (Vector2){ (float)(cx + 22), (float)(GH - 114 - lift + head_dy) },
                            (Vector2){ (float)cx, (float)(GH - 78 - lift + head_dy) }, beard);
    ImageDrawCircle(&img, cx, GH - 124 - lift + head_dy, 5, (Color){ 214, 140, 120, 255 });
    ImageDrawCircle(&img, cx - 9, GH - 132 - lift + head_dy, 2, dark);
    ImageDrawCircle(&img, cx + 9, GH - 132 - lift + head_dy, 2, dark);
    if (smile > 0)       ImageDrawLine(&img, cx - 5, GH - 112 - lift + head_dy, cx + 5, GH - 112 - lift + head_dy, dark);
    else if (smile < 0)  ImageDrawLine(&img, cx - 5, GH - 108 - lift + head_dy, cx + 5, GH - 112 - lift + head_dy, dark);
    ImageDrawTriangle(&img, (Vector2){ (float)(cx - 26), (float)(GH - 138 - lift + head_dy) },
                            (Vector2){ (float)(cx + 26), (float)(GH - 138 - lift + head_dy) },
                            (Vector2){ (float)(cx + 6), 6.0f + (float)(head_dy + (lift ? 0 : 14)) }, hat);

    return img;
}
