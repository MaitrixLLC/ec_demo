#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stddef.h>
#include "ec_demo_1.h"

/* ec_demo.c -- Demonstrate error correcting product accumulation unit on Arria 10

*/

// local state variables, accessable through accessor functions only
static int fd_reg, fd_lut, fd_data, fd_digs;    // file descriptors are global now
static unsigned short reg16_mem[32];    // just temp storage, and NOT a shadow register

static VAL lut_A[BAT_NUM][PROD_NUM], lut_B[BAT_NUM][PROD_NUM];
static VAL data_sums[1024];
static unsigned char test_buf[1024];
static ECDIG ecdigs[1024];
static unsigned int rng_state = 0x12345678;
static int gd, gm;    // graphics handles
struct ecRegisters *Regs = (void *)reg16_mem;


int main2(int argc, char *argv[]) {

  int i, j;
  int address;
  VAL test;
  VAL *lut_ptr;
  unsigned short reg_val;
  unsigned int reg_adr;
  int rc;
  void *data_ptr;
  VAL *data_sums_ptr;
  ECDIG *ecdigits_ptr;
  int keyval;
  char key;
  char temp[100];
  ECDigState dig_states;  

  printf("testing ec a10 demo\r\n");

  if(openDevFiles() != EC_OK) {
    printf("error opening Xillybus device files\r\n");
    exit(1);
  }

  while(1) {

    init_regs();
    writeRandtoLUT();
    printf("resetting\r\n");
    reset();

    usleep(1000); 

    if(readAllInfo() == EC_OK) {
      data_sums_ptr = returnDataSums();
      ecdigits_ptr = returnECdigs();
      printf("                                   9 8 7 6 5 4 3 2 1 0\r\n");
      for(i=0; i<16; i++) {
//      printf("data_sums[%x] = %8lx.%08lx : ", i, data_sums[i].word32[1], data_sums[i].word32[0]);
        printf("data_sums[%x] = %8x.%08x : ", i, data_sums_ptr[i].word32[1], data_sums_ptr[i].word32[0]);
//      print_err_digs(ecdigits_ptr[i].ecdig);

        getECDigCodes(ecdigits_ptr[i].ecdig, &dig_states);
        sprint_err_digs(temp, &dig_states);
        printf("%s", temp);
        printf("\r\n");
      }
      printf("\r\n");
      printf("freq: %lf MHz \r\n", calc_freq((unsigned int)(Regs->clock_cnt)));
      printf("\r\n");
    }
    else {
      printf("Error detected\r\n");
    }

    printf("Hit enter to continue or 'q' to exit\r\n");
 
    keyval = getchar();
    key = keyval & 0xff;
//    printf("keyval %c", (char)key);
//    printf("\r\n");

    if(key == 'q') break;

    if(key == 'r') {
      reset_rng();
      printf("rng state reset\r\n");
    }

  }

  close(fd_reg);
  close(fd_lut);
  close(fd_data);
  close(fd_digs);

  return 0;
}

// routine to read all value and 
enum EC_STATE readAllInfo(void)
{
unsigned char *data_ptr;
int ret_code = EC_OK;

    if((ret_code = read_regs(0, &reg16_mem[0], 8)) != EC_OK) {
      return(ret_code);
    }

    if(Regs->ecdigs_cnt == 0x10) {
      data_ptr = (void *)returnECdigs();
      allread(fd_digs, data_ptr, 64);     
    }
    else {
//    printf("incorrect number of ec digits detected\r\n");
      return(ECDIGS_CNT_ERR);
    }

    if(Regs->datafifo_cnt == 0x20) {
      data_ptr = (void *)returnDataSums();
      allread(fd_data, data_ptr, 128);
    }
    else {
//    printf("incorrect number of values detected\r\n");
      return(DATASUM_CNT_ERR);
    }

    return(ret_code);
}

void writeRandtoLUT(void)
{
    randomize_buf_A();
    randomize_buf_B();

    wr_lut_A((void *)lut_A, PROD_NUM*BAT_NUM);
    wr_lut_B((void *)lut_B, PROD_NUM*BAT_NUM);
}

// returns pointer to the register structure
struct ecRegisters *getRegPtr(void)
{
  return (Regs);
}

// returns pointer to the product accumulation data for graphics display
VAL *returnDataSums(void)
{
  return(data_sums);
}

// returns pointer to the ec digit data for graphics display
ECDIG *returnECdigs(void)
{
  return(ecdigs);
}


void closeDevFiles(void)
{
  close(fd_reg);
  close(fd_lut);
  close(fd_data);
  close(fd_digs);
}

enum EC_STATE openDevFiles(void)
{

  fd_reg = open("/dev/xillybus_mem_16", O_RDWR);
  if (fd_reg < 0) {
//  if (errno == ENODEV)
//      fprintf(stderr, "(Maybe %s a read-only file?)\n", file_name);

    perror("Failed to open xillybus_mem_16");
    return(DEV_OPEN_ERROR);
//    exit(1);
  }

  fd_lut = open("/dev/xillybus_mem_32", O_WRONLY);
  if (fd_lut < 0) {
//  if (errno == ENODEV)
//      fprintf(stderr, "(Maybe %s a read-only file?)\n", argv[1]);

    perror("Failed to open xillybus_mem_32");
    return(DEV_OPEN_ERROR);
//    exit(1);
  }

  fd_data = open("/dev/xillybus_read_data_32", O_RDONLY);
  if (fd_data < 0) {
//  if (errno == ENODEV)
//      fprintf(stderr, "(Maybe %s a read-only file?)\n", argv[1]);

    perror("Failed to open xillybus_read_data_32");
    return(DEV_OPEN_ERROR);
//    exit(1);
  }

  fd_digs = open("/dev/xillybus_read_ecdigs_32", O_RDONLY);
  if (fd_digs < 0) {
//  if (errno == ENODEV)
//      fprintf(stderr, "(Maybe %s a read-only file?)\n", argv[1]);

    perror("Failed to open xillybus_read_ecdigs_32");
    return(DEV_OPEN_ERROR);
//    exit(1);
  }

  return(EC_OK);

}


void reset(void)
{

  if (lseek(fd_reg, 0xf*2, SEEK_SET) < 0) {
    perror("Failed to seek in reset routine");
    exit(1);
  }
  
  reg16_mem[0xf] = 1;           // set reset to one

  allwrite(fd_reg, (void *)&reg16_mem[0xf], 1*NUM_BYTES_PER_REG);

}

// routine to parse the err_digs code and complete the ECDigState structure
// for a single value retrieval
void getECDigCodes(unsigned int err_digs, ECDigState *ecdig_state)
{
unsigned int err_digit;
unsigned int zero_cntr = 0;
unsigned int ones_cntr = 0;
int index;

  err_digs &= 0x7fffff;
  for(int i=0; i<10; i++) {

    err_digit = err_digs & 0x3; 
    ecdig_state->dig_code[i] = err_digit;  // lsdigit first versus index
    err_digs = err_digs >> 2;

    if(err_digit == 0) {    // a zero count of 10 means no error
      zero_cntr++;
    }
    else {            // a ones count of all 0x1's means un-corrected error
      ones_cntr++;
    }

  }  

  ecdig_state->ec_code = err_digs;  // & 0x7;   // ec_code now mapped to upper bits of err_digs word
  ecdig_state->num_ones = ones_cntr;
  ecdig_state->num_zeroes = zero_cntr;

}

void sprint_err_digs(char *s, ECDigState *dig_states)
{
unsigned int err_digit;
unsigned int zero_cntr = 0;
unsigned int ones_cntr = 0;
unsigned char digits[10];
int index;
//ECDigState dig_states;

//  getECDigCodes(err_digs, &dig_states);

  index = 0;
  if(dig_states->num_zeroes == 10) {
    for(int i=0; i<10; i++) {
      s[index] = ' ';   // two spaces each iteration the hard way
      index++;
      s[index] = ' ';
      index++;
    }
    s[index] = 0;    
    return;
  }

  if(dig_states->num_ones == 10) {
    for(int i=0; i<10; i++) {
      s[index] = '?';
      index++;
      s[index] = ' ';
      index++;
    }
    s[index] = 0;    
    return;
  }

  for(int i=9; i>=0; i--) {   // lsdigit is first in array, so print in reverse
    switch (dig_states->dig_code[i]) {
      case 0 :
        s[index] = 'c';
        break;
      case 1 :
        s[index] = ' ';
        break;
      case 2 :
        s[index] = 'e';
        break;
      case 3 :
        s[index] = 'e';
        break;
    }
    index++;
    s[index] = ' ';
    index++;
  }
  s[index] = 0;

}

// make sure string storage 's' is large enough, ~25 chars
void sprint_err_digs_old(char *s, unsigned int err_digs)
{
unsigned int err_digit;
unsigned int zero_cntr = 0;
unsigned int ones_cntr = 0;
unsigned char digits[10];
int index;

  err_digs &= 0xfffff;
  for(int i=0; i<10; i++) {
   
    err_digit = err_digs & 0xc0000;
    err_digs = err_digs << 2;
    err_digit = (err_digit >> 18) & 0x3;

    if(err_digit == 0) {
      zero_cntr++;
    }
    else {
      ones_cntr++;
    }

    digits[i] = err_digit;
  }

  index = 0;
  if(zero_cntr == 10) {
    for(int i=0; i<10; i++) {
      s[index] = ' ';   // two spaces each iteration the hard way
      index++;
      s[index] = ' ';
      index++;
    }
    s[index] = 0;    
    return;
  }

  if(ones_cntr == 10) {
    for(int i=0; i<10; i++) {
      s[index] = '?';
      index++;
      s[index] = ' ';
      index++;
    }
    s[index] = 0;    
    return;
  }

  
  for(int i=0; i<10; i++) {
    switch (digits[i]) {
      case 0 :
        s[index] = 'c';
        break;
      case 1 :
        s[index] = ' ';
        break;
      case 2 :
        s[index] = 'e';
        break;
      case 3 :
        s[index] = 'e';
        break;
    }
    index++;
    s[index] = ' ';
    index++;
  }
  s[index] = 0;

}


void print_err_digs(unsigned int err_digs)
{
unsigned int err_digit;
unsigned int zero_cntr = 0;
unsigned int ones_cntr = 0;
unsigned char digits[10];

  err_digs &= 0xfffff;
  for(int i=0; i<10; i++) {
   
    err_digit = err_digs & 0xc0000;
    err_digs = err_digs << 2;
    err_digit = (err_digit >> 18) & 0x3;

    if(err_digit == 0) {
      zero_cntr++;
    }
    else {
      ones_cntr++;
    }

    digits[i] = err_digit;
  }


  if(zero_cntr == 10) {
    for(int i=0; i<10; i++) {
      printf("  ");
    }
    return;
  }

  if(ones_cntr == 10) {
    for(int i=0; i<10; i++) {
      printf("? ");
    }
    return;
  }

  
  for(int i=0; i<10; i++) {
    switch (digits[i]) {
      case 0 :
        printf("c"); // this is the corrected digit
        break;
      case 1 :
        printf(" "); // digit OK
        break;
      case 2 :
        printf("e"); // shouldn't get this
        break;
      case 3 :
        printf("e"); // ditto
        break;
    }

    printf(" ");
  }

}

double calc_freq(unsigned int count)
{
double ref_period = 200e-6;   // 200 us for reference period (10000 clks)
double freq;

  freq = 30.0/(ref_period/count);

  return(freq/1000000.0);

}

enum EC_STATE read_clock_count(unsigned short *count)
{
  unsigned short value;
  ssize_t bytes_read;

  if(lseek(fd_reg, offsetof(struct ecRegisters, clock_cnt), SEEK_SET) < 0) {
    return DEV_SEEK_ERR;
  }

  do {
    bytes_read = read(fd_reg, &value, sizeof(value));
  } while(bytes_read < 0 && errno == EINTR);

  if(bytes_read != sizeof(value)) {
    return REG_READ_ERR;
  }

  *count = value;
  return EC_OK;
}

// read any number of registers into the register buffer
// these are 16 bit reads, and indexes are register indexes, not character indexes
enum EC_STATE read_regs(unsigned int reg_adr, unsigned short *reg_buf, int num_regs) {

  if (lseek(fd_reg, reg_adr*NUM_BYTES_PER_REG, SEEK_SET) < 0) {
    perror("Failed to seek in read_regs");
    return(DEV_SEEK_ERR);
    exit(1);
  }

  allread(fd_reg, (unsigned char *)&reg_buf[reg_adr], 2*num_regs);

  if(reg_buf[2] != 0x1234) {
    printf("register read incorrect value\r\n");
    return(REG_READ_ERR);
  }

  if((reg_buf[0] & 0x01) != 0x01) {
    printf("ec demo not ready\r\n");
    return(NOT_DONE);
  }

  return(EC_OK);

}


void init_regs(void)
{
int reg_adr;

  reg16_mem[CNTRL_ADR] = 0;           // set to one for quick test
  reg16_mem[BAT_NUM_ADR] = BAT_NUM;
  reg16_mem[PROD_NUM_ADR] = PROD_NUM;   
  reg16_mem[0xf] = 0;
  reg_adr = CNTRL_ADR;

  if (lseek(fd_reg, reg_adr, SEEK_SET) < 0) {
    perror("Failed to seek in register init");
    exit(1);
  }

  allwrite(fd_reg, (void *)&reg16_mem[CNTRL_ADR], 16*NUM_BYTES_PER_REG);

}

void randomize_buf_A(void)
{
int num_bats, num_prods;
unsigned long long temp;

num_bats = 0;
  for(num_bats=0; num_bats<BAT_NUM; num_bats++) {

    for(num_prods=0; num_prods<PROD_NUM; num_prods++) {

      lut_A[num_bats][num_prods].val = lsfr_rng();    // store the least significant word first
      temp = lsfr_rng();
      temp &= 0x80000fff;
      temp = temp << 32;
      lut_A[num_bats][num_prods].val |= temp;
    }

  }

}

void randomize_buf_B(void)
{
int num_bats, num_prods;
unsigned long long temp;

num_bats = 0;
  for(num_bats=0; num_bats<BAT_NUM; num_bats++) {

    for(num_prods=0; num_prods<PROD_NUM; num_prods++) {

      lut_B[num_bats][num_prods].val = lsfr_rng();    // store the least significant word first
      temp = lsfr_rng();
      temp &= 0x80000fff;
      temp = temp << 32;
      lut_B[num_bats][num_prods].val |= temp;

    }

  }

}

void set_lut_select(unsigned short select_val)
{


  if (lseek(fd_reg, CNTRL_ADR, SEEK_SET) < 0) {
    perror("Failed to seek in set_lut_select");
    exit(1);
  }

  if(!select_val) {
    reg16_mem[CNTRL_ADR] &= 0xfffe;       // clear the lut_select bit

  }
  else if(select_val == 1) {

    reg16_mem[CNTRL_ADR] |= 1;           // set lut_select bit to one 

  }
  else {
    printf("illegal value in lut_select routine\r\n");
    exit(1);
  }

  allwrite(fd_reg, (void *)&reg16_mem[CNTRL_ADR], 1*NUM_BYTES_PER_REG);

}

// transfers the LUT values into the hardware LUTs
// write the fraction word first, then the integer word
void wr_lut_A(unsigned char *lut_ptr, unsigned int len)
{
  set_lut_select(0);

  if (lseek(fd_lut, 0, SEEK_SET) < 0) {
    perror("Failed to seek in wr_lut_A\r\n");
    exit(1);
  }
  allwrite(fd_lut, lut_ptr, 2*len*NUM_BYTES_PER_WORD);

}

void wr_lut_B(unsigned char *lut_ptr, unsigned int len)
{
  set_lut_select(1);

  if (lseek(fd_lut, 0, SEEK_SET) < 0) {
    perror("Failed to seek in wr_lut_A\r\n");
    exit(1);
  }
  
  allwrite(fd_lut, lut_ptr, 2*len*NUM_BYTES_PER_WORD); 

}

/*
   Plain write() may not write all bytes requested in the buffer, so
   allwrite() loops until all data was indeed written, or exits in
   case of failure, except for EINTR. The way the EINTR condition is
   handled is the standard way of making sure the process can be suspended
   with CTRL-Z and then continue running properly.

   The function has no return value, because it always succeeds (or exits
   instead of returning).

   The function doesn't expect to reach EOF either.
*/

void allwrite(int fd, unsigned char *buf, int len) {
  int sent = 0;
  int rc;
  int attempts = 0;

//  printf("entering allwrite\r\n");
  while (sent < len) {
    rc = write(fd, buf + sent, len - sent);
//    printf("after the write function\r\n");

    if ((rc < 0) && (errno == EINTR))
      continue;

    if (rc < 0) {
      perror("allwrite() failed to write");
      exit(1);
    }

    if (rc == 0) {
      fprintf(stderr, "Reached write EOF (?!)\n");
      exit(1);
    }

//    printf("allwrite\r\n");

    sent += rc;
    attempts += 1;
    if(attempts > 2) break;
  }

  if(sent != len) {
    printf(" allwrite failed at fd=%d, only wrote %d bytes\r\n", fd, sent);
  }
}


void allread(int fd, unsigned char *buf, int len) {
int rc, cnt;
int attempts = 0;

cnt = 0;

  while(cnt != len) {
    rc = read(fd, buf, len);

    if((rc < 0) && (errno == EINTR)) 
      continue;

    if (rc < 0) {
      perror("allread failed to read\r\n");
    }

    if (rc == 0) {
      fprintf(stderr, "Reached read EOF. \n");
      exit(0);
    }
    else {
      cnt += rc;
    }

    attempts += 1;
    if(attempts > 2) break;

  }

  if(cnt != len) {
    printf("allread failed at fd=%d with only %d read\r\n", fd, cnt);
  }

}


void rand_test(void)
{
  while(1) {
//    printf("num = %d\r\n", rand());
    printf("lsfr= %x\r\n", lsfr_rng());
    getchar();
  }
}

void reset_rng(void)
{
  rng_state = 0x12345678;
}

#define XOR_TAPS 0x23000000
#define OR_TAPS 0x80000000
unsigned int lsfr_rng(void)
{
int i;

  for(i=0; i<32; i++) {

    if(rng_state & 0x1) {

      rng_state ^= (XOR_TAPS << 1);
      rng_state = rng_state >> 1;
      rng_state |= OR_TAPS;
    }
    else {
      rng_state = rng_state >> 1;
    }

  }
  return(rng_state);
}



