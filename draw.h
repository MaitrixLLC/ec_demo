
#include <GL/glut.h>  // GLUT, include glu.h and gl.h

#ifndef DRAW_H

#define DRAW_H 1

#define DESIGN_MAX_X  1920       // design coordinates for layout uses
#define DESIGN_MAX_Y  1080
#define IMAGE_Y_MAX 325

#define CLOCK_BAR_XMIN 1500
#define CLOCK_BAR_YMIN 375
#define CLOCK_BAR_YMAX 1025

#define PERCENT_BAR_XMIN 1700
#define PERCENT_BAR_YMIN 375
#define PERCENT_BAR_YMAX 1025

#define WHITE {1.0, 1.0, 1.0}
static GLfloat white[3] = WHITE;
#define LT_WHITE {0.8, 0.8, 0.8}
static GLfloat lt_white[3] = LT_WHITE;
#define LT_BROWN {0.8, 0.5, 0.3}
static GLfloat lt_brown[3] = LT_BROWN;
#define RED {1.0, 0.0, 0.0}
static GLfloat red[3] = RED;
#define LT_RED {0.9, 0.2, 0.2}
static GLfloat lt_red[3] = LT_RED;
#define YELLOW  {1.0, 1.0, 0.0}
static GLfloat yellow[3] = YELLOW;
#define DK_YELLOW {0.7, 0.7, 0.0}
static GLfloat dk_yellow[3] = DK_YELLOW;
#define ORANGE  {1.0, 0.5, 0.0}
static GLfloat orange[3] = ORANGE;
#define GREEN   {0.0, 1.0, 0.0}
static GLfloat green[3] = GREEN;
#define LT_GREEN {0.2, 0.5, 0.2}
static GLfloat lt_green[3] = LT_GREEN;
#define BLUEGREEN {0.0, 1.0, 1.0}
static GLfloat bluegreen[3] = BLUEGREEN;
#define BLUE {0.0, 0.0, 1.0}
static GLfloat blue[3] = BLUE;
#define LT_BLUE {0.3, 0.5, 0.8}
static GLfloat lt_blue[3] = LT_BLUE;
#define LT_BLUE2 {0.7, 0.8, 1.0}
static GLfloat lt_blue2[3] = LT_BLUE2;
#define PURPLE {1.0, 0.0, 1.0}
static GLfloat purple[3] = PURPLE;
#define GREY {0.2, 0.2, 0.2}
static GLfloat grey[3] = GREY;
#define LT_GREY {0.5, 0.5, 0.5}
static GLfloat lt_grey[3] = LT_GREY;
#define BLACK {0.0, 0.0, 0.0}
static GLfloat black[3];

struct ShapeAttributes {

  int width;
  int height;
  void *color;

  int indent;  
  int text_offset1;
  int text_offset2;
  void *font;
  void *fcolor;
  char *text1;
  char *text2;

  int arrow_span;   // head of the arrow metrics
  int arrow_len;

};
typedef struct ShapeAttributes ShapeAttr;

struct ArrowAttributes {

  int stroke;
  int len;
  void *color;

  int indent;  
  int text_offset1; 
  void *font;
  void *fcolor;
  char *text1;

  int arrow_span;   // head of the arrow metrics
  int arrow_len;

};
typedef struct ArrowAttributes ArrowAttr;

struct BoundBox {   // bounding box returns the bounding coordiantes of shape drawn
  int x1;
  int y1;
  int x2;
  int y2;
  int mid_x;
  int mid_y;
};
typedef struct BoundBox Box;

struct Point {
  int x;
  int y;
};
typedef struct Point Pnt;

#define RIGHT 0
#define LEFT 1
#define UP 2
#define DOWN 3

void drawGrid(void);
Box drawBlock(int x, int y, ShapeAttr *shape);
Pnt drawArrow(int x, int y, int dir, ArrowAttr *shape);
void drawCross(int x, int y, int span, float width, float *color);
void drawFixedText(int x, int y, int width, char *string, void *font, float *color);
void drawText(int x, int y, char *string, void *font, float *color);
void drawIsoTriangle(int x_top, int y_top, int x_bot, int y_bot, int dir, float *color);
void drawBox(int x_top, int y_top, int x_bot, int y_bot, float *color);
void drawLine(int x1, int y1, int x2, int y2, float size, float *color);
void drawEmptyBox(int x1, int y1, int x2, int y2, float size, float *color);

static float x_mid = (float)(DESIGN_MAX_X/2.0);
static float y_mid = (float)(DESIGN_MAX_Y/2.0);


#endif

