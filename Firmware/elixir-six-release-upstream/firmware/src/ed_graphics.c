/* SPDX-License-Identifier: GPL-3.0-only */
#define ED_BOOT_HOLD_MS 3700u
/* UI-only graphics. Row-RLE images live in flash; the existing DMA strip is reused. */
#include "ed_ui_assets.h"
#include "ed_ui_fonts.h"
#define ED_PINK RGB(237,66,173)
#define ED_TEXT RGB(244,245,246)
#define ED_MID RGB(168,175,177)
#define ED_DARK RGB(8,11,12)
#define ED_HEAD RGB(28,34,36)
#define ED_LINE RGB(57,65,68)
static uint16_t ed_plate_color(uint32_t y)
{
    (void)y;return RGB(8,10,12); /* Nonzero RGB565 floor: no quantized black footer band. */
}
static void ed_image_region(const ed_image_t *im,int32_t sx,int32_t sy,int32_t w,int32_t h,int32_t dx,int32_t dy)
{
    int32_t row;
    for(row=0;row<h;++row) {
        int32_t x=0,y=sy+row,oy=dy+row;
        const uint8_t *p;
        if(y<0 || y>=im->h || oy<0 || oy>=(int32_t)cv_h)continue;
        p=im->data+im->row[y];
        while(x<sx+w && x<im->w) {
            int32_t n=*p++,a,b,i;uint16_t c=(uint16_t)((uint16_t)p[0]<<8|p[1]);p+=2;
            a=x>sx ? x : sx;b=x+n<sx+w ? x+n : sx+w;
            for(i=a;i<b;++i) {
                int32_t ox=dx+i-sx;
                if(ox>=0 && ox<(int32_t)cv_w)cv_px[oy*cv_w+ox]=swap16(c);
            }
            x+=n;
        }
    }
}
static void ed_image(const ed_image_t *im,int32_t x,int32_t y)
{
    ed_image_region(im,0,0,im->w,im->h,x,y);
}
static void ed_gui_begin(uint32_t x,uint32_t y,uint32_t w,uint32_t h)
{
    /* The opaque frame restores every pixel: avoid clearing the same area first. */
    cv_prepare(w,h,ed_plate_color(y+h/2));ed_image_region(&ED_IMG_frame,x,y,w,cv_h,0,0);
}
static void ed_gui_frame(void)
{
    uint32_t y;
    for(y=0;y<240;y+=60) {ed_gui_begin(0,y,240,60);cv_blit(0,y);}
}
static void ed_text(int32_t x,int32_t cy,int32_t w,const aafont_t *font,const char *text,uint16_t ink,uint16_t bg)
{
    char fit[64];const aag_t *cap=&font->g[glyph(font,'H')];
    text_fit(fit,sizeof fit,text,font,w);
    cv_text_on(x+ink_in(font,fit,w),cy-cap->by-cap->bh/2,font,fit,ink,bg);
}
static const ed_image_t *const ed_icons[]={&ED_IMG_icon0,&ED_IMG_icon1,&ED_IMG_icon2,
    &ED_IMG_icon3,&ED_IMG_icon4,&ED_IMG_icon5,&ED_IMG_icon6,&ED_IMG_icon7,&ED_IMG_icon8};
static void ed_gui_header(const char *title,uint32_t icon,const char *right,int browser)
{
    ed_gui_begin(6,6,228,32);ed_image(ed_icons[icon],14,3);
    {
        char fit[40];text_fit(fit,sizeof fit,title,&AF_EDH,browser ? 100 : 146);
        const aag_t *cap=&AF_EDH.g[glyph(&AF_EDH,'H')];
        cv_text_on(47,15-cap->by-cap->bh/2,&AF_EDH,fit,ED_TEXT,ED_HEAD);
    }
    if(browser)ed_text(158,15,62,&AF_EDS,right,ED_MID,ED_HEAD);
    else {
        cv_rrect(198,6,25,19,3,RGB(83,96,100),ED_HEAD);
        cv_rrect(199,7,23,17,2,RGB(18,23,25),RGB(83,96,100));
        ed_text(199,15,23,&AF_EDM,right,ED_PINK,RGB(18,23,25));
    }
    cv_blit(6,6);
}
static void ed_gui_knob(int32_t cx,int32_t cy,uint32_t position,int bipolar,int small,int disabled,uint32_t row)
{
    uint32_t i,start=bipolar ? 64u : 0u;
    const int8_t (*point)[6]=small ? ED_POINT_small : ED_POINT_large;
    const ed_image_t *base=small ? &ED_IMG_knob_small : row ? &ED_IMG_knob_bottom : &ED_IMG_knob_top;
    ed_image(base,cx-base->w/2,cy-base->h/2);
    if(position>128)position=128;
    if(position<start) {i=position;position=start;start=i;}
    for(i=start+1;i<=position;++i) {
        cv_line(cx+point[i-1][0],cy+point[i-1][3],cx+point[i][0],cy+point[i][3],disabled ? ED_LINE : ED_PINK);
        cv_line(cx+point[i-1][0]+1,cy+point[i-1][3],cx+point[i][0]+1,cy+point[i][3],disabled ? ED_LINE : ED_PINK);
    }
    /* Pointer uses the original position, including the negative bipolar half. */
    i=bipolar && start<64 ? start : position;
    cv_line(cx+point[i][1],cy+point[i][4],cx+point[i][2],cy+point[i][5],disabled ? ED_LINE : RGB(244,105,190));
}
static void ed_gui_splash(void)
{
    uint32_t y;
    for(y=0;y<240;y+=60) {
        cv_begin(240,60,RGB(16,20,22));ed_image_region(&ED_IMG_splash,0,y,240,60,0,0);cv_blit(0,y);
    }
}
