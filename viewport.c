/*
 * Viewport.c: GLUT/OpenGL GUI Implementation of EC_DEMO
   Copyright (c) 2022, MaiTRIX, LLC
 */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <GL/glut.h>  // GLUT, include glu.h and gl.h
#include "draw.h"
#include "ec_demo_1.h"

#define CLOCK_MAX_FREQ 600.0
#define CLOCK_SPEC_FREQ 380.0
#define CLOCK_CHANGE_PERCENT 1
#define PAUSED_CLOCK_POLL_MS 100
#define DONE_POLL_INTERVAL_US 1000
#define DONE_MAX_CHECKS 10
#define PLL_LOCK_MASK 0x0002u
#define RESULT_COUNT 16

void *font = GLUT_BITMAP_TIMES_ROMAN_24;
void *fonts[] =
{
  GLUT_BITMAP_8_BY_13,
  GLUT_BITMAP_9_BY_15,
  GLUT_BITMAP_TIMES_ROMAN_10,
  GLUT_BITMAP_TIMES_ROMAN_24,
  GLUT_BITMAP_HELVETICA_10,
  GLUT_BITMAP_HELVETICA_12,  
  GLUT_BITMAP_HELVETICA_18
};
char defaultMessage[] = "GLUT means OpenGL.";
char *message = defaultMessage;
char *message2 = "1234517890";

struct ecStatistics {

  int num_correct;
  int num_corrected;
  int num_uncorrected;
  int num_errors;
  int num_samples;

  float percent_num_correct;
  float percent_num_corrected;
  float percent_num_uncorrected;
  float percent_num_errors;

  int ready;

};
typedef struct ecStatistics ecStats;

void initShapes(void);
void output(float x, float y, char *string);
void reshape(GLsizei width, GLsizei height);
void drawPipe(int x, int y);
void processNormalKeys(unsigned char key, int x, int y);
void processSpecialKeys(int key, int x, int y);
void update_ec_percentage(ecStats *sample, int sample_limit);
void update_ec_percent_bar(void);

static ArrowAttr large_arrow;
static ShapeAttr datamem;
static ShapeAttr forward;
static ShapeAttr dualfifo;
static ShapeAttr mac;
static ShapeAttr ec_unit;
static ShapeAttr norm;
static ShapeAttr reverse;
static ShapeAttr pcie;
static ecStats stats_accum = {0, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 0};
static int single_step_mode;
static int prng_injection_enabled;
static unsigned int prng_mask = PRNG_MASK_MAX;
static int run_pending;
static int done_timeout_reported;
static enum EC_STATE read_status = NOT_DONE;
static unsigned long long corrected_error_count;
static unsigned long long uncorrectable_error_count;
static unsigned long long done_timeout_count;
static unsigned long long signature_error_count;
static ECDigState result_digits[RESULT_COUNT];
static unsigned short displayed_clock_count;

static void run_demo_once(void);

static int test_val1 = 0x12345678;

void initShapes(void)
{

   large_arrow.len = 60;      // define default large arrow attributes
   large_arrow.stroke = 16;
   large_arrow.arrow_span = 7;
   large_arrow.arrow_len = 7;
   large_arrow.color = &black;
   
   datamem.width = 130;
   datamem.height = 70;
   datamem.indent = 15;
   datamem.text_offset1 = 40;
   datamem.text_offset2 = 14;
   datamem.font = GLUT_BITMAP_HELVETICA_18;
   datamem.text1 = "DATA A";
   datamem.text2 = "MEMORY";
   datamem.color = &purple;
   datamem.fcolor = &white;

   forward.width = 130;
   forward.height = 70;
   forward.indent = 15;
   forward.text_offset1 = 40;
   forward.text_offset2 = 14;
   forward.font = GLUT_BITMAP_HELVETICA_18;
   forward.text1 = "FORWARD";
   forward.text2 = "CONVERT";
   forward.color = &lt_blue;
   forward.fcolor = &white;
    
   dualfifo.width = 80;
   dualfifo.height = 80;
   dualfifo.indent = 15;
   dualfifo.text_offset1 = 50;
   dualfifo.text_offset2 = 25;
   dualfifo.font = GLUT_BITMAP_HELVETICA_18;
   dualfifo.text1 = "2 Clk";
   dualfifo.text2 = "FIFO";
   dualfifo.color = &orange;
   dualfifo.fcolor = &white;
  
   mac.width = 135;
   mac.height = 200;
   mac.indent = 15;
   mac.text_offset1 = 125;
   mac.text_offset2 = 100;
   mac.font = GLUT_BITMAP_HELVETICA_18;
   mac.text1 = "Multiply &";
   mac.text2 = "Accumulate";
   mac.color = &purple;
   mac.fcolor = &white;  

   ec_unit.width = 120;
   ec_unit.height = 70;
   ec_unit.indent = 15;
   ec_unit.text_offset1 = 40;
   ec_unit.text_offset2 = 15;
   ec_unit.font = GLUT_BITMAP_HELVETICA_18;
   ec_unit.text1 = "Error";
   ec_unit.text2 = "Correction";
   ec_unit.color = &lt_red;
   ec_unit.fcolor = &white;  
  
   norm.width = 110;
   norm.height = 70;
   norm.indent = 15;
   norm.text_offset1 = 40;
   norm.text_offset2 = 15;
   norm.font = GLUT_BITMAP_HELVETICA_18;
   norm.text1 = "Normalize";
   norm.text2 = "Unit";
   norm.color = &lt_green;
   norm.fcolor = &white;     
   
   reverse.width = 110;
   reverse.height = 70;
   reverse.indent = 15;
   reverse.text_offset1 = 40;
   reverse.text_offset2 = 15;
   reverse.font = GLUT_BITMAP_HELVETICA_18;
   reverse.text1 = "Reverse";
   reverse.text2 = "Convert";
   reverse.color = &lt_blue;
   reverse.fcolor = &white;   

   pcie.width = 75;
   pcie.height = 120;
   pcie.indent = 15;
   pcie.text_offset1 = 60;
   pcie.text_offset2 = 30;
   pcie.font = GLUT_BITMAP_HELVETICA_18;
   pcie.text1 = "PCIE";
   pcie.text2 = "Bus";
   pcie.color = &lt_brown;
   pcie.fcolor = &white;          

}

 
// Initialize OpenGL Graphics 
void initGL() {
   // Set "clearing" or background color
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Black and opaque
}


void output(float x, float y, char *string)
{
  int len, i;

  glRasterPos2f(x, y);
  len = (int) strlen(string);
  for (i = 0; i < len; i++) {
    glutBitmapCharacter(font, string[i]);
  }
}

void processNormalKeys(unsigned char key, int x, int y)
{

  if(key == 27) {
    closeDevFiles();
    exit(0);    // escape key quites the program
  }
  else if(key == 's' || key == 'S') {
    single_step_mode = !single_step_mode;
    glutPostRedisplay();
  }
  else if(key == 'c' || key == 'C') {
    corrected_error_count = 0;
    uncorrectable_error_count = 0;
    done_timeout_count = 0;
    signature_error_count = 0;
    glutPostRedisplay();
  }
  else if(key == 'i' || key == 'I') {
    prng_injection_enabled = !prng_injection_enabled;
    glutPostRedisplay();
  }
  else if(key == '[') {
    prng_mask >>= 1;
    glutPostRedisplay();
  }
  else if(key == ']') {
    prng_mask = ((prng_mask << 1) | 1u) & PRNG_MASK_MAX;
    glutPostRedisplay();
  }
  else if(single_step_mode && (key == ' ' || key == '\r')) {
    run_demo_once();
  }

}

void processSpecialKeys(int key, int x, int y)
{

  switch (key) {

    case GLUT_KEY_F1 :


      break;
    case GLUT_KEY_F2 :


      break;
    case GLUT_KEY_F10 :


      break;

  }

}

void drawPipe(int x, int y)
{
  Box retBox;
  Pnt retPnt1, retPnt2;

   retBox = drawBlock(x, y, &datamem);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);
   datamem.text1 = "DATA B";
   retBox = drawBlock(x, y+100, &datamem);
   retPnt2 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   large_arrow.color = &lt_grey;

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(forward.height/2), &forward);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);
   retBox = drawBlock(retPnt2.x+1, retPnt2.y-(forward.height/2), &forward);
   retPnt2 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   drawBox(retPnt1.x+dualfifo.width/2, retPnt1.y-dualfifo.height, retPnt1.x+dualfifo.width/2+340, retPnt1.y-dualfifo.height+260, lt_blue2);

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(dualfifo.height/2), &dualfifo);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);
   retBox = drawBlock(retPnt2.x+1, retPnt2.y-(dualfifo.height/2), &dualfifo);
   retPnt2 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(mac.height*0.25), &mac);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(dualfifo.height/2), &dualfifo);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(ec_unit.height/2), &ec_unit);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(norm.height/2), &norm);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   large_arrow.color = &black;

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(reverse.height/2), &reverse);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow); 

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(dualfifo.height/2), &dualfifo);
   retPnt1 = drawArrow(retBox.x2, retBox.mid_y, RIGHT, &large_arrow);

   large_arrow.color = &black;   

   retBox = drawBlock(retPnt1.x+1, retPnt1.y-(pcie.height/2), &pcie);

}

void update_ec_percentage(ecStats *sample, int sample_limit)
{

  stats_accum.num_correct += sample->num_correct;
  stats_accum.num_corrected += sample->num_corrected;
  stats_accum.num_uncorrected += sample->num_uncorrected;
  stats_accum.num_samples += sample->num_samples;
  stats_accum.num_errors += sample->num_errors;

//  printf("stats_accum.num_samples %d", stats_accum.num_samples);

  if(stats_accum.num_samples > sample_limit) {
    sample->percent_num_correct = (float)stats_accum.num_correct/(float)stats_accum.num_samples;
    sample->percent_num_corrected = (float)stats_accum.num_corrected/(float)stats_accum.num_samples;
    sample->percent_num_uncorrected = (float)stats_accum.num_uncorrected/(float)stats_accum.num_samples;
    sample->percent_num_errors = (float)stats_accum.num_errors/(float)stats_accum.num_samples;
    sample->ready = 1;

    stats_accum.num_correct = 0;
    stats_accum.num_corrected = 0;
    stats_accum.num_uncorrected = 0;
    stats_accum.num_samples = 0;
    stats_accum.num_errors = 0;

    stats_accum.percent_num_correct = sample->percent_num_correct;
    stats_accum.percent_num_corrected = sample->percent_num_corrected;
    stats_accum.percent_num_uncorrected = sample->percent_num_uncorrected;
    stats_accum.percent_num_errors = sample->percent_num_errors;
    stats_accum.ready = 1;

  }

}

static void draw_pll_status(enum EC_STATE read_status)
{
  char *pll_label = "PLL STATUS UNAVAILABLE";
  float *pll_color = lt_white;

  // FIFO count errors are reported after a successful register read.
  if(read_status == EC_OK || read_status == ECDIGS_CNT_ERR ||
     read_status == DATASUM_CNT_ERR) {
    if(getRegPtr()->flags & PLL_LOCK_MASK) {
      pll_label = "PLL LOCKED";
      pll_color = green;
    }
    else {
      pll_label = "PLL UNLOCKED";
      pll_color = lt_red;
    }
  }

  drawBox(50, 465, 455, 525, grey);
  drawText(65, 503, pll_label, GLUT_BITMAP_HELVETICA_10, pll_color);
}

void update_clock_bar(void)
{
int y_scale;
float y_scale_val;
int i, ifreq, clkbar_y, clkspec_y;
double freq;
char temp[100];

  freq = calc_freq(displayed_clock_count);

  ifreq = (int)(freq+0.5);
  clkbar_y = CLOCK_BAR_YMAX-((CLOCK_BAR_YMAX-CLOCK_BAR_YMIN) * freq/CLOCK_MAX_FREQ);
  clkspec_y = CLOCK_BAR_YMAX-((CLOCK_BAR_YMAX-CLOCK_BAR_YMIN) * CLOCK_SPEC_FREQ/CLOCK_MAX_FREQ);

  drawBox(CLOCK_BAR_XMIN-50, CLOCK_BAR_YMAX+28, CLOCK_BAR_XMIN+80, CLOCK_BAR_YMIN-25, lt_grey);
  drawEmptyBox(CLOCK_BAR_XMIN-1, CLOCK_BAR_YMAX+1, CLOCK_BAR_XMIN+27, CLOCK_BAR_YMIN, 3.0, white);
  drawLine(CLOCK_BAR_XMIN-2, clkspec_y, CLOCK_BAR_XMIN+27, clkspec_y, 2.0, red);  

  y_scale = CLOCK_BAR_YMAX;
  y_scale_val = 0.0;
  while(y_scale > CLOCK_BAR_YMIN)  {
    sprintf(temp, "%3.0f", y_scale_val);
    drawText(CLOCK_BAR_XMIN+40, y_scale+4, temp, GLUT_BITMAP_8_BY_13, white); 
    drawLine(CLOCK_BAR_XMIN+25, y_scale, CLOCK_BAR_XMIN+35, y_scale, 1.0, white);
    y_scale_val += 50.0;
    y_scale = CLOCK_BAR_YMAX-((CLOCK_BAR_YMAX-CLOCK_BAR_YMIN) * (y_scale_val/CLOCK_MAX_FREQ));
  }

  sprintf(temp, "%4.0lf", freq);
  drawText(CLOCK_BAR_XMIN-40, CLOCK_BAR_YMIN-7, "Clock (MHz)", GLUT_BITMAP_HELVETICA_18, white); 
  
  if(ifreq <= CLOCK_SPEC_FREQ) {
    drawBox(CLOCK_BAR_XMIN, CLOCK_BAR_YMAX, CLOCK_BAR_XMIN+25, clkbar_y, green);
    drawLine(CLOCK_BAR_XMIN-50, clkbar_y, CLOCK_BAR_XMIN+25, clkbar_y, 2.0, green);  
    drawText(CLOCK_BAR_XMIN-98, clkbar_y+6, temp, GLUT_BITMAP_HELVETICA_18, white);
    sprintf(temp, "MHz");
    drawText(CLOCK_BAR_XMIN-97, clkbar_y+26, temp, GLUT_BITMAP_HELVETICA_18, white);
  }
  else if(freq < CLOCK_MAX_FREQ) {
    drawBox(CLOCK_BAR_XMIN, CLOCK_BAR_YMAX, CLOCK_BAR_XMIN+25, clkspec_y, green);
    drawBox(CLOCK_BAR_XMIN, clkspec_y, CLOCK_BAR_XMIN+25, clkbar_y, red);
    drawLine(CLOCK_BAR_XMIN-50, clkbar_y, CLOCK_BAR_XMIN+25, clkbar_y, 2.0, red); 
    drawText(CLOCK_BAR_XMIN-98, clkbar_y+6, temp, GLUT_BITMAP_HELVETICA_18, white);
    sprintf(temp, "MHz");
    drawText(CLOCK_BAR_XMIN-97, clkbar_y+26, temp, GLUT_BITMAP_HELVETICA_18, white);
  }

}

void update_ec_percent_bar(void)
{
int y_scale;
float y_scale_val;
int i, grn_y, yel_y, red_y;    
int grn_span, yel_span, red_span;  // y_spans
char temp[100];

  grn_span = (PERCENT_BAR_YMAX-PERCENT_BAR_YMIN) * stats_accum.percent_num_correct;
  yel_span = (PERCENT_BAR_YMAX-PERCENT_BAR_YMIN) * stats_accum.percent_num_corrected;
  red_span = (PERCENT_BAR_YMAX-PERCENT_BAR_YMIN) * stats_accum.percent_num_uncorrected;

  grn_y = PERCENT_BAR_YMAX - grn_span;
  yel_y = grn_y - yel_span;
  red_y = yel_y - red_span;

  drawBox(PERCENT_BAR_XMIN-50, PERCENT_BAR_YMAX+28, PERCENT_BAR_XMIN+80, PERCENT_BAR_YMIN-25, lt_grey);
  drawEmptyBox(PERCENT_BAR_XMIN-1, PERCENT_BAR_YMAX+1, PERCENT_BAR_XMIN+27, PERCENT_BAR_YMIN, 3.0, white);

  drawBox(PERCENT_BAR_XMIN, PERCENT_BAR_YMAX, PERCENT_BAR_XMIN+25, grn_y, green);
  drawBox(PERCENT_BAR_XMIN, grn_y, PERCENT_BAR_XMIN+25, yel_y, yellow);
  drawBox(PERCENT_BAR_XMIN, yel_y, PERCENT_BAR_XMIN+25, red_y, red);

  drawText(PERCENT_BAR_XMIN-40, PERCENT_BAR_YMIN-7, "Error Rate", GLUT_BITMAP_HELVETICA_18, white); 

  y_scale = PERCENT_BAR_YMAX;
  y_scale_val = 0.0;
  while(y_scale >= PERCENT_BAR_YMIN)  {
    sprintf(temp, "%3.0f%%", y_scale_val);
    drawText(PERCENT_BAR_XMIN+40, y_scale+4, temp, GLUT_BITMAP_8_BY_13, white); 
    drawLine(PERCENT_BAR_XMIN+25, y_scale, PERCENT_BAR_XMIN+35, y_scale, 1.0, white);
    y_scale_val += 10.0;
    y_scale = PERCENT_BAR_YMAX-((PERCENT_BAR_YMAX-PERCENT_BAR_YMIN) * (y_scale_val/100.0));
  }

}

static void draw_command_menu(void)
{
  char counter[48];
  float *mode_color = single_step_mode ? yellow : lt_green;
  float *step_color = single_step_mode ? white : lt_white;

  drawBox(50, 545, 455, 922, grey);
  drawBox(50, 545, 57, 922, mode_color);
  drawText(68, 573, single_step_mode ? "Mode: Single step" : "Mode: Continuous",
           GLUT_BITMAP_HELVETICA_12, mode_color);
  snprintf(counter, sizeof(counter), "Corrected errors: %llu", corrected_error_count);
  drawText(68, 602, counter, GLUT_BITMAP_HELVETICA_10,
           corrected_error_count ? yellow : white);
  snprintf(counter, sizeof(counter), "Uncorrectable errors: %llu", uncorrectable_error_count);
  drawText(68, 632, counter, GLUT_BITMAP_HELVETICA_10,
           uncorrectable_error_count ? lt_red : white);
  snprintf(counter, sizeof(counter), "Done bit timeouts: %llu", done_timeout_count);
  drawText(68, 662, counter, GLUT_BITMAP_HELVETICA_10,
           done_timeout_count ? yellow : white);
  snprintf(counter, sizeof(counter), "0x1234 read errors: %llu", signature_error_count);
  drawText(68, 692, counter, GLUT_BITMAP_HELVETICA_10,
           signature_error_count ? lt_red : white);
  drawLine(68, 702, 437, 702, 1.0, lt_grey);

  drawText(68, 728, "S", GLUT_BITMAP_HELVETICA_10, yellow);
  drawText(233, 728, single_step_mode ? "Resume running" : "Enter single step",
           GLUT_BITMAP_HELVETICA_10, white);
  drawText(68, 758, "Space / Enter", GLUT_BITMAP_HELVETICA_10,
           single_step_mode ? yellow : lt_white);
  drawText(233, 758, "Run one step", GLUT_BITMAP_HELVETICA_10, step_color);
  drawText(68, 788, "C", GLUT_BITMAP_HELVETICA_10, yellow);
  drawText(233, 788, "Clear counters", GLUT_BITMAP_HELVETICA_10, white);
  snprintf(counter, sizeof(counter), "Next PRNG: %s  Mask: 0x%02X",
           prng_injection_enabled ? "On" : "Off", prng_mask);
  drawText(68, 818, counter, GLUT_BITMAP_HELVETICA_10,
           prng_injection_enabled ? lt_green : lt_white);
  drawText(68, 848, "I", GLUT_BITMAP_HELVETICA_10, yellow);
  drawText(233, 848, "Toggle injection", GLUT_BITMAP_HELVETICA_10, white);
  drawText(68, 878, "[ / ]", GLUT_BITMAP_HELVETICA_10, yellow);
  drawText(233, 878, "More / less often", GLUT_BITMAP_HELVETICA_10, white);
  drawText(68, 908, "Esc", GLUT_BITMAP_HELVETICA_10, yellow);
  drawText(233, 908, "Quit", GLUT_BITMAP_HELVETICA_10, white);
}

void display() {
  
  Box retBox;
  Pnt retPnt1, retPnt2;
  int val = 0x12345678;
  int i, width;
  VAL *data_sums_ptr;
  char sval[100];
  char temp[100];  
  

  glClear(GL_COLOR_BUFFER_BIT);   // Clear the color buffer with current clearing color
//   output(0.0, 0.0, "EC CORRECT DEMO - MaiTRIX, LLC");
   

  drawBox(0, 0, DESIGN_MAX_X-1, IMAGE_Y_MAX, white);
//   drawText(700, 24, "Error Correcting Arithmetic Demo - MaiTRIX, llc", GLUT_BITMAP_TIMES_ROMAN_24, black);
   
//  drawGrid();

  drawPipe(50, 75);
  drawBox(475, 350, 1175, 375, orange);
  drawBox(475, 375, 1175, 950, lt_blue);
  width = 12;

  if(read_status == EC_OK) {
    data_sums_ptr = returnDataSums();   // retrieve all data accumulations
    
    sprintf(temp, "RNS DIGITS in ERROR  : ");
    drawText(695, 370, temp, GLUT_BITMAP_HELVETICA_18, white);    
    sprintf(temp, "9 8 7 6 5 4 3 2 1 0");
    drawFixedText(925, 370, width, temp, GLUT_BITMAP_HELVETICA_18, white);
    for(i=0; i<RESULT_COUNT; i++) {
      ECDigState *ecdig_state = &result_digits[i];
      sprintf(sval, "data_sums[%x] = %8x.%08x : ", i, data_sums_ptr[i].word32[1], data_sums_ptr[i].word32[0]);
      float *result_color = red;
      if(ecdig_state->ec_code == EC_RESULT_CORRECT) {
        result_color = green;
      }
      else if(ecdig_state->ec_code == EC_RESULT_CORRECTED) {
        result_color = yellow;
      }
      drawFixedText(500, 400+(i*35), width, sval, GLUT_BITMAP_HELVETICA_18, result_color);
      if(ecdig_state->ec_code != EC_RESULT_CORRECT) {
        sprint_err_digs(temp, ecdig_state);
        drawFixedText(925, 400+(i*35), width, temp, GLUT_BITMAP_HELVETICA_18, result_color);
      }

      sprintf(temp, "code: %x", ecdig_state->ec_code);
      drawFixedText(1200, 400+(i*35), width, temp, GLUT_BITMAP_HELVETICA_18, white);  

    }
  }

  draw_pll_status(read_status);
  draw_command_menu();
  update_clock_bar();
  update_ec_percent_bar();

//   glFlush();  // Render now (old rendering function)
   glutSwapBuffers();  // new rendering function
}

/* Handler for window re-size event. Called back when the window first appears and
   whenever the window is re-sized with its new width and height */
void reshape(GLsizei width, GLsizei height) {  // GLsizei for non-negative integer
   // Compute aspect ratio of the new window
   if (height == 0) height = 1;                // To prevent divide by 0
   GLfloat aspect = (GLfloat)width / (GLfloat)height;
 
   // Set the viewport to cover the new window
   glViewport(0, 0, width, height);
 
   // Set the aspect ratio of the clipping area to match the viewport
   glMatrixMode(GL_PROJECTION);  // To operate on the Projection matrix
   glLoadIdentity();             // Reset the projection matrix
   if (width >= height) {
     // aspect >= 1, set the height from -1 to 1, with larger width
//      gluOrtho2D(-1.0 * aspect, 1.0 * aspect, -1.0, 1.0);
      gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
   } else {
      // aspect < 1, set the width to -1 to 1, with larger height
     //gluOrtho2D(-1.0, 1.0, -1.0 / aspect, 1.0 / aspect);
     gluOrtho2D(-1.0, 1.0, -1.0, 1.0);

   }
}

static void run_demo_once(void)
{
  ecStats stats = {0};
  int done = 0;

  if(!run_pending) {
    init_regs();
    writeRandtoLUT();
    configure_prng_injection(prng_injection_enabled, prng_mask);
    reset();
    done_timeout_reported = 0;
  }

  // Recheck the same run. readAllInfo only reads the FIFOs after done is high.
  for(int check = 0; check < DONE_MAX_CHECKS; check++) {
    usleep(DONE_POLL_INTERVAL_US);
    read_status = readAllInfo(&done);
    if(read_status != NOT_DONE) {
      break;
    }
  }
  run_pending = !done;
  displayed_clock_count = getRegPtr()->clock_cnt;
  if(read_status == EC_OK) {
    const ECDIG *raw_digits = returnECdigs();
    for(int i = 0; i < RESULT_COUNT; i++) {
      getECDigCodes(raw_digits[i].ecdig, &result_digits[i]);
      switch(result_digits[i].ec_code) {
        case EC_RESULT_CORRECT: stats.num_correct++; break;
        case EC_RESULT_CORRECTED: stats.num_corrected++; break;
        case EC_RESULT_UNCORRECTED: stats.num_uncorrected++; break;
        default: stats.num_errors++; break;
      }
    }
    corrected_error_count += stats.num_corrected;
    uncorrectable_error_count += stats.num_uncorrected;
    stats.num_samples = RESULT_COUNT;
    update_ec_percentage(&stats, 256);
  }
  else if(read_status == NOT_DONE && !done_timeout_reported) {
    done_timeout_count++;
    done_timeout_reported = 1;
    fprintf(stderr, "FPGA done bit stayed low for all %d checks after reset (flags=0x%04x).\n",
            DONE_MAX_CHECKS, (unsigned int)getRegPtr()->flags);
  }
  else if(read_status == REG_READ_ERR) {
    signature_error_count++;
  }

  display();
}

static void poll_paused_clock(void)
{
  unsigned short count;
  if(read_clock_count(&count) != EC_OK) {
    return;
  }

  // Frequency is proportional to the counter, so compare counts directly.
  int change = abs((int)count - displayed_clock_count);
  if(change > 0 && change * 100 >= displayed_clock_count * CLOCK_CHANGE_PERCENT) {
    displayed_clock_count = count;
    glutPostRedisplay();
  }
}

void myTimerFunc(int flag)
{
  if(single_step_mode) {
    poll_paused_clock();
    glutTimerFunc(PAUSED_CLOCK_POLL_MS, myTimerFunc, 0);
  }
  else {
    run_demo_once();
    glutTimerFunc(10, myTimerFunc, 0);
  }
}
 
/* Main function: GLUT runs as a console application starting at main() */
int main(int argc, char** argv) {

  if(openDevFiles() != EC_OK) {
    return EXIT_FAILURE;
  }
  puts("PCIe FPGA detected. Opened all four Xillybus device files.");
  fflush(stdout);

  initShapes();                  // init my shapes structures
  glutInit(&argc, argv);          // Initialize GLUT
  glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
  glutInitWindowSize(640, 480);   // Set the window's initial width & height - non-square
  glutInitWindowPosition(50, 50); // Position the window's initial top-left corner
  glutCreateWindow("MaiTRIX Error Correcting Arithmetic Demo");  // Create window with the given title
  glutDisplayFunc(display);       // Register callback handler for window re-paint event
  glutReshapeFunc(reshape);       // Register callback handler for window re-size event
//   glutIdleFunc(display);         // IDle event handler, for testing
  glutTimerFunc(250, myTimerFunc, 0);
  glutSetKeyRepeat(GLUT_KEY_REPEAT_OFF);
  glutKeyboardFunc(processNormalKeys);
  glutSpecialFunc(processSpecialKeys);
  initGL();                       // Our own OpenGL initialization
   
  glutMainLoop();                 // Enter the infinite event-processing loop
  return 0;
}
