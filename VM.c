// my .h includes
#include "VMfunctions.h"

int main(int argc, char *argv[])
{
  // Load arguments
  LoadArgs(argc,argv);
  //Setup
  signal(SIGINT, handle_interrupt);
  disable_input_buffering();
//sets condition flag to zero to start
  reg[R_COND] = FL_ZRO;

  enum {PC_START = 0x3000};// address 0x3000 is standard starting position
  reg[R_PC] = PC_START;// sets the starting memory address to 0x3000

 int running = 1;

  while (running) {
  /*Fetch*/
  uint16_t instr = mem_read(reg[R_PC]++);
  uint16_t op = instr >> 12;

    switch (op) {
      case OP_ADD:
        Add(instr);
        break;
      case OP_AND:
        And(instr);
        break;
      case OP_NOT:
        Not(instr);
        break;
      case OP_BR:
        Branch(instr);
        break;
      case OP_JMP:
        Jump(instr);
        break;
      case OP_JSR:
        Jsr(instr);
        break;
      case OP_LD:
        load(instr);
        break;
      case OP_LDI:
        LDI(instr);
        break;
      case OP_LDR:
        LDR(instr);
        break;
      case OP_LEA:
        LEA(instr);
        break;
      case OP_ST:
        ST(instr);
        break;
      case OP_STI:
        STI(instr);
        break;
      case OP_STR:
        STR(instr);
        break;
      case OP_TRAP:
        running = TRAP(instr);
        break;
      case OP_RES:
        abort();
      case OP_RTI:
        abort();
      default:
        //BadCode()
        break;
    }
    
  }
  restore_input_buffering();

  return EXIT_SUCCESS;
}
