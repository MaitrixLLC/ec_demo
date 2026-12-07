// HEADER file - ec_demo_1.h - for ec_demo_1.c routines
#ifndef EC_DEMO_H
#define EC_DEMO_H 1


union val_entry {

  unsigned long long int val;
  unsigned int word32[2];
  unsigned char byte[8];

};
typedef union val_entry VAL;

union ecdig_entry {
  unsigned int ecdig;
  unsigned char byte[4];

};
typedef union ecdig_entry ECDIG;

enum EC_RESULT_CODE { EC_RESULT_CORRECT = 0, EC_RESULT_CORRECTED = 1, EC_RESULT_UNCORRECTED = 2 };

struct ecDigitState {
  int ec_code;      // code for the whole value
  int num_ones;     // number of 0x1 codes, each indicates value is not OK when digit is masked
  int num_zeroes;   // number of 0x0 codes, each indicates value is OK when digit is masked
  int dig_code[10]; // recorded digit codes
};
typedef struct ecDigitState ECDigState;


// registers mapping - MUST STAY ORDERED PER REGISTER ADDRESSES
struct ecRegisters {
  unsigned short flags;
  unsigned short datafifo_cnt;
  unsigned short test_val1;
  unsigned short test_val2;
  unsigned short ecdigs_cnt;
  unsigned short ec_digs_empty;
  unsigned short datafifo_empty;
  unsigned short clock_cnt;
};

enum EC_STATE {EC_OK, NOT_DONE, DEV_OPEN_ERROR, DEV_SEEK_ERR, REG_READ_ERR, ECDIGS_CNT_ERR, DATASUM_CNT_ERR, DEV_READ_ERR};

void allwrite(int fd, unsigned char *buf, int len);
enum EC_STATE allread(int fd, unsigned char *buf, int len);
void rand_test(void);
unsigned int lsfr_rng(void);
void init_regs(void);
void randomize_buf_A(void);
void randomize_buf_B(void);
void wr_lut_A(unsigned char *lut_ptr, unsigned int len);
void wr_lut_B(unsigned char *lut_ptr, unsigned int len);
void set_lut_select(unsigned short select_val);
enum EC_STATE read_regs(unsigned int reg_adr, unsigned short *reg_buf, int num_regs);
void reset(void);
double calc_freq(unsigned int count);
enum EC_STATE read_clock_count(unsigned short *count);
void print_err_digs(unsigned int err_digs);
enum EC_STATE openDevFiles(void);
void closeDevFiles(void);
VAL *returnDataSums(void);
ECDIG *returnECdigs(void);
struct ecRegisters *getRegPtr(void);
void reset_rng(void);
void writeRandtoLUT(void);
void configure_prng_injection(int enabled, unsigned int mask);
enum EC_STATE readAllInfo(int *done);
void sprint_err_digs_old(char *s, unsigned int err_digs);
void getECDigCodes(unsigned int err_digs, ECDigState *ecdig_state);
void sprint_err_digs(char *s, ECDigState *dig_states);  // now uses getECDigCodes parser

#define NUM_BYTES_PER_REG 2
#define NUM_BYTES_PER_WORD 4
#define PROD_NUM 16
#define BAT_NUM 16
#define PRNG_MASK_MAX 0xffu

#define CNTRL_ADR 0
#define BAT_NUM_ADR 1   // these are word addresses
#define PROD_NUM_ADR 2   


#endif    // end of #ifndef EC_DEMO_H
