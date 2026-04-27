#pragma once
//general
#include <stdio.h>
#include <stdint.h>
#include <signal.h>


//unix libs
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/termios.h>
#include <sys/mman.h>

//memory mapped register
enum {
  MR_KBSR = 0xFE00,
  MR_KBDR = 0XFE02,
};

//codes for TRAP
enum{
  TRAP_GETC = 0X20,
  TRAP_OUT = 0X21,
  TRAP_PUTS = 0X22,
  TRAP_IN = 0X23,
  TRAP_PUTSP = 0X24,
  TRAP_HALT = 0X25,
};

#define MEMORY_MAX (1 << 16)
static uint16_t memory[MEMORY_MAX];

/*register names */
enum {
  R_R0 = 0,
  R_R1,
  R_R2,
  R_R3,
  R_R4,
  R_R5,
  R_R6,
  R_R7,
  R_PC, // program counter
  R_COND,
  R_COUNT
};

static uint16_t reg[R_COUNT];

//condition flags
enum {
  FL_POS = 1 << 0, /* P */
  FL_ZRO = 1 << 1, /* Z */
  FL_NEG = 1 << 2, /* N */
};

enum {
  OP_BR = 0,/*Branch */
  OP_ADD,/*add */
  OP_LD,/*load */
  OP_ST,/*store */
  OP_JSR,/*jump register */
  OP_AND,/* bitwise and */
  OP_LDR,/*Load Register */
  OP_STR,/*Store Register */
  OP_RTI,/*unused */
  OP_NOT,/*bitwise not */
  OP_LDI,/*load indirect */
  OP_STI,/*store indirect */
  OP_JMP,/*jump */
  OP_RES,/*reserved (unused) */
  OP_LEA,/*load effective address */
  OP_TRAP,/*execute trap */
};


//
void disable_input_buffering();
void restore_input_buffering();
uint16_t check_key();
void handle_interrupt(int signal);
uint16_t swap16(uint16_t x);
void read_image_file(FILE* file);
int read_image(const char* image_path);
void LoadArgs(int argc,char *argv[]);
uint16_t sign_extend(uint16_t x, int bit_count);
void mem_write(uint16_t address, uint16_t val);
uint16_t mem_read(uint16_t address);
void update_flags(uint16_t r);
void Add(uint16_t instr);
void And(uint16_t instr);
void Not(uint16_t instr);
void Branch(uint16_t instr);
void Jump(uint16_t instr);
void Jsr(uint16_t instr);
void load(uint16_t instr);
void LDI(uint16_t instr);
void LDR(uint16_t instr);
void LEA(uint16_t instr);
void ST(uint16_t instr);
void STI(uint16_t instr);
void STR(uint16_t instr);
bool TRAP(uint16_t instr);





