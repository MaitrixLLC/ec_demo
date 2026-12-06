#include <stdio.h>
#include <string.h>
#include "draw.h"

Box drawBlock(int x, int y, ShapeAttr *shape)
{
Box box;

   drawBox(x, y, x+shape->width, y+shape->height, shape->color);
   drawText(x+shape->indent, y+shape->height-shape->text_offset1, shape->text1, shape->font, shape->fcolor);
   drawText(x+shape->indent, y+shape->height-shape->text_offset2, shape->text2, shape->font, shape->fcolor);

   box.x1=x;
   box.y1=y;
   box.x2=x+shape->width;
   box.y2=y+shape->height;

   box.mid_x = (box.x1+box.x2)/2;
   box.mid_y = (box.y1+box.y2)/2;

   return(box);

}

Pnt drawArrow(int x, int y, int dir, ArrowAttr *shape)
{
Pnt retPnt;
int y_off, x_off;

  y_off = -shape->stroke/2;     // redundant, more efficient way, but good for now
  x_off = -shape->stroke/2;

  if(dir == RIGHT) {  // horizontal
    drawBox(x, y+y_off, x+shape->len-shape->arrow_len, y+shape->stroke+y_off, shape->color);
    drawIsoTriangle(x+shape->len-shape->arrow_len, y-shape->arrow_span+y_off, x+shape->len, y+shape->stroke+shape->arrow_span+y_off, dir, shape->color);
    retPnt.x = x+shape->len;
    retPnt.y = y; //+shape->stroke/2+y_off;
  }
  else if(dir == LEFT) {
    drawBox(x-(shape->len-shape->arrow_len), y+y_off, x, y+shape->stroke+y_off, shape->color);
    drawIsoTriangle(x-shape->len, y-shape->arrow_span+y_off, x-(shape->len-shape->arrow_len), y+shape->stroke+shape->arrow_span+y_off, dir, shape->color);
    retPnt.x = x-shape->len;
    retPnt.y = y; //+shape->stroke/2+y_off;
  }
  else if(dir == UP) {  // vertical
    drawBox(x+x_off, y-(shape->len-shape->arrow_len), x+shape->stroke+x_off, y, shape->color);
    drawIsoTriangle(x-shape->arrow_span+x_off, y-shape->len, x+shape->stroke+shape->arrow_span+x_off, y-(shape->len-shape->arrow_len), dir, shape->color);
    retPnt.x = x; //+shape->stroke/2+x_off;
    retPnt.y = y-shape->len;
  }
  else {    // DOWN
    drawBox(x+x_off, y, x+shape->stroke+x_off, y+shape->len-shape->arrow_len,  shape->color);
    drawIsoTriangle(x-shape->arrow_span+x_off, y+shape->len-shape->arrow_len,   x+shape->stroke+shape->arrow_span+x_off, y+shape->len, dir, shape->color);
    retPnt.x = x; //+shape->stroke/2+x_off;
    retPnt.y = y+shape->len;

  }

  return(retPnt);

}

void drawCross(int x, int y, int span, float width, float *color)
{
  drawLine(x-span, y, x+span, y, width, color);
  drawLine(x, y-span, x, y+span, width, color);
}

void drawFixedText(int x, int y, int width, char *string, void *font, float *color)
{
int len, i;
float xf, yf;

//  x_mid = (float)(DESIGN_MAX_X/2.0);    // now global
//  y_mid = (float)(DESIGN_MAX_Y/2.0);

//  printf("x_mid=%f, y_mid=%f\r\n", x_mid, y_mid);

  yf = -(y-y_mid)/y_mid;

  glColor3f(color[0], color[1], color[2]);
  
  len = (int) strlen(string);
  for (i = 0; i < len; i++) {
    xf = (x-x_mid)/x_mid;
    glRasterPos2f(xf, yf);  
    glutBitmapCharacter(font, string[i]);
    x = x + width;
  }    

}

void drawText(int x, int y, char *string, void *font, float *color)
{
  int len, i;
  float xf, yf;

//  x_mid = (float)(DESIGN_MAX_X/2.0);
//  y_mid = (float)(DESIGN_MAX_Y/2.0);

//  printf("x_mid=%f, y_mid=%f\r\n", x_mid, y_mid);

  xf = (x-x_mid)/x_mid;
  yf = -(y-y_mid)/y_mid;

  glColor3f(color[0], color[1], color[2]);
  glRasterPos2f(xf, yf);  
  len = (int) strlen(string);
  for (i = 0; i < len; i++) {
    glutBitmapCharacter(font, string[i]);
  }    


}

// dir = 0, horizontal pointing right
// dir = 1, horizontal point left
// dir = 2, vertical pointing up
// dir = 3, vertical pointing down
void drawIsoTriangle(int x1, int y1, int x2, int y2, int dir, float *color)
{
//float x_mid, y_mid;
float x1_f, y1_f, x2_f, y2_f;
float pt1[2], pt2[2], pt3[2];

  if((x1<0) || (x1>=DESIGN_MAX_X)) return;
  if((x2<0) || (x2>=DESIGN_MAX_X)) return;
  if((y1<0) || (y1>=DESIGN_MAX_Y)) return;
  if((y2<0) || (y2>=DESIGN_MAX_Y)) return;

//  x_mid = (float)(DESIGN_MAX_X/2.0);
//  y_mid = (float)(DESIGN_MAX_Y/2.0);

  x1_f = (x1-x_mid)/x_mid;
  y1_f = -(y1-y_mid)/y_mid;
  x2_f = (x2-x_mid)/x_mid;
  y2_f = -(y2-y_mid)/y_mid;

  if(dir == 0) {    // horiz point to right
    pt1[0] = x1_f;
    pt1[1] = y1_f;
    pt2[0] = x1_f;
    pt2[1] = y2_f;
    pt3[0] = x2_f;
    pt3[1] = -((y2+y1)/2 - y_mid)/y_mid;
  }
  else if(dir == 1) { // horiz point to left
    pt1[0] = x1_f;
    pt1[1] = -((y2+y1)/2 - y_mid)/y_mid;
    pt2[0] = x2_f;
    pt2[1] = y2_f;
    pt3[0] = x2_f;
    pt3[1] = y1_f;

  }
  else if(dir == 2) {   // vert pointing up
    pt1[0] = ((x2+x1)/2 - x_mid)/x_mid;
    pt1[1] = y1_f;
    pt2[0] = x1_f;
    pt2[1] = y2_f;
    pt3[0] = x2_f;
    pt3[1] = y2_f;    
  }
  else {    // vert. pointing down
    pt1[0] = x1_f;
    pt1[1] = y1_f;
    pt2[0] = ((x2+x1)/2 - x_mid)/x_mid;
    pt2[1] = y2_f;
    pt3[0] = x2_f;
    pt3[1] = y1_f;

  }

//  printf("x_mid=%f, y_mid=%f\r\n", x_mid, y_mid);

//  printf("pt1[0]=%f, pt1[1]=%f\r\n", pt1[0], pt1[1]);
//  printf("pt2[0]=%f, pt2[1]=%f\r\n", pt2[0], pt2[1]);
//  printf("pt3[0]=%f, pt3[1]=%f\r\n", pt3[0], pt3[1]);
  
  glBegin(GL_TRIANGLES);

    glColor3f(color[0], color[1], color[2]);
    glVertex2f(pt1[0], pt1[1]);   
    glVertex2f(pt2[0], pt2[1]);
    glVertex2f(pt3[0], pt3[1]);

  glEnd();


}


// my draw box routine, which will be self scaling
void drawBox(int x_top, int y_top, int x_bot, int y_bot, float *color)
{
//float x_mid, y_mid;
float xf_top, yf_top, xf_bot, yf_bot;

  if((x_top<0) || (x_top>=DESIGN_MAX_X)) return;
  if((y_top<0) || (y_top>=DESIGN_MAX_Y)) return;

//  x_mid = (float)(DESIGN_MAX_X/2.0);
//  y_mid = (float)(DESIGN_MAX_Y/2.0);

//  printf("x_mid=%f, y_mid=%f\r\n", x_mid, y_mid);

  xf_top = (x_top-x_mid)/x_mid;
  yf_top = -(y_top-y_mid)/y_mid;
  xf_bot = (x_bot-x_mid)/x_mid;
  yf_bot = -(y_bot-y_mid)/y_mid;

//  printf("xf_top=%f, yf_top=%f, xf_bot=%f, yf_bot=%f\r\n", xf_top, yf_top, xf_bot, yf_bot);

  if(1) {
    glBegin(GL_QUADS);
    glColor3f(color[0], color[1], color[2]);

    glVertex2f(xf_top, yf_top);
    glVertex2f(xf_top, yf_bot);
    glVertex2f(xf_bot, yf_bot);
    glVertex2f(xf_bot, yf_top);

    glEnd();
  }

}

void drawLine(int x1, int y1, int x2, int y2, float size, float *color) 
{
//float x_mid, y_mid;
float xf_top, yf_top, xf_bot, yf_bot;
float x1f, y1f, x2f, y2f;

  if((x1<0) || (x1>=DESIGN_MAX_X)) return;
  if((y1<0) || (y1>=DESIGN_MAX_Y)) return;
  if((x2<0) || (x2>=DESIGN_MAX_X)) return;
  if((y2<0) || (y2>=DESIGN_MAX_Y)) return;

//  x_mid = (float)(DESIGN_MAX_X/2.0);
//  y_mid = (float)(DESIGN_MAX_Y/2.0);

//  printf("x_mid=%f, y_mid=%f\r\n", x_mid, y_mid);

  x1f = (x1-x_mid)/x_mid;
  y1f = -(y1-y_mid)/y_mid;
  x2f = (x2-x_mid)/x_mid;
  y2f = -(y2-y_mid)/y_mid;

//  printf("xf_top=%f, yf_top=%f, xf_bot=%f, yf_bot=%f\r\n", xf_top, yf_top, xf_bot, yf_bot);
  glColor3f(color[0], color[1], color[2]);
  glLineWidth(size);

  if(1) {
    glBegin(GL_LINES);

    glVertex2f(x1f, y1f);
    glVertex2f(x2f, y2f);

    glEnd();
  }

}

// my draw empty box routine, which will be self scaling
void drawEmptyBox(int x1, int y1, int x2, int y2, float size, float *color)
{

  if((x1<0) || (x1>=DESIGN_MAX_X)) return;
  if((y1<0) || (y1>=DESIGN_MAX_Y)) return;
  if((x2<0) || (x2>=DESIGN_MAX_X)) return;
  if((y2<0) || (y2>=DESIGN_MAX_Y)) return;

  drawLine(x1, y1, x1, y2, size, color);
  drawLine(x1, y2, x2, y2, size, color);
  drawLine(x2, y2, x2, y1, size, color);
  drawLine(x2, y1, x1, y1, size, color);

}

void drawGrid(void)
{
char s[25];

  for(int i=0; i<DESIGN_MAX_Y; i+=25) {

    drawLine(0, i, DESIGN_MAX_X-1, i, 1.0, grey);
    sprintf(s, "%d", i);
    if(i<=IMAGE_Y_MAX) {    
      drawText(4, i, s, GLUT_BITMAP_8_BY_13, grey);
    }
    else {
      drawText(4, i, s, GLUT_BITMAP_8_BY_13, white);
    }
  }

  for(int i=0; i<DESIGN_MAX_X; i+=25) {
    
    if(!(i%100) && (i)) {
      drawLine(i, 0, i, 325, 1.0, red);
      drawLine(i, 325, i, DESIGN_MAX_Y-1, 1.0, lt_red);
      sprintf(s, "%d", i);
      drawText(i, 23, s, GLUT_BITMAP_9_BY_15, grey);
    }
    else {
      drawLine(i, 0, i, DESIGN_MAX_Y-1, 1.0, grey);
    }
  }

}

