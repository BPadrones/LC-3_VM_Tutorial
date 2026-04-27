#include "VMfunctions.h"

struct termios original_tio;


void disable_input_buffering()
{
    tcgetattr(STDIN_FILENO, &original_tio);
    struct termios new_tio = original_tio;
    new_tio.c_lflag &= ~ICANON & ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);
}

void restore_input_buffering()
{
    tcsetattr(STDIN_FILENO, TCSANOW, &original_tio);
}

uint16_t check_key()
{
    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    return select(1, &readfds, NULL, NULL, &timeout) != 0;
}

void handle_interrupt(int signal){
  restore_input_buffering();
  printf("\n");
  exit(-2);
}

uint16_t swap16(uint16_t x){
  return (x << 8) | (x >> 8);
}

void read_image_file(FILE* file){
  uint16_t origin;
  fread(&origin,sizeof(origin),1,file);
  origin = swap16(origin);

  uint16_t max_read = MEMORY_MAX - origin;
  uint16_t *p = memory+origin;
  size_t read = fread(p, sizeof(uint16_t), max_read, file);

  while(read-- > 0){
    *p = swap16(*p);
    ++p;
  }
  return;
}

int read_image(const char* image_path){
  FILE* file = fopen(image_path,"rb");
  if (!file) {
    return 0;
  }
  read_image_file(file);
  fclose(file);
  return 1;
}

void LoadArgs(int argc,char *argv[]){
// Load arguments
  if(argc < 2){
    printf("lc3 [file-image1] . . .\n");
      exit(2);
  }

  for(int j = 1;j < argc;j++){
    if(!read_image(argv[j])){
      printf("failed to load image %s\n",argv[j]);
      exit(1);
    }
  }
}

uint16_t sign_extend(uint16_t x, int bit_count){
if ((x >> (bit_count-1)) & 1) {
    x |= (0xFFFF << bit_count);
}
  return x;
}

void mem_write(uint16_t address, uint16_t val){
 memory[address] = val;
  return;
}


uint16_t mem_read(uint16_t address){
  if (address == MR_KBSR) {
    if (check_key()) {
      memory[MR_KBSR] = (1 << 15);
      memory[MR_KBDR] = getchar();
    }else{
      memory[MR_KBSR] = 0;
    }
  }
  return memory[address];

}

void update_flags(uint16_t r){
  if (reg[r] == 0) {
  reg[R_COND] = FL_ZRO;
  }else if (reg[r] >> 15) {
    reg[R_COND] = FL_NEG;
  }else{
    reg[R_COND] = FL_POS;
  }
}

void Add(uint16_t instr){
  //loads byte info for dest register into r0
  uint16_t r0 = (instr >> 9) & 0x7;
  //loads byte infor for the first argument into r1
  uint16_t r1 = (instr >> 6) & 0x7;
  //checks the immediate mode flag
  uint16_t imm_flag =(instr >> 5) & 0x1; 
  if (imm_flag) {
    //this flag is fi they hard code what to add. 
    uint16_t imm5 = sign_extend(instr & 0x1F,5);
    reg[r0] = reg[r1]+imm5;
    //this takes the rest of the register which is the second addent. extends the sign into a 16 bit one. then adds with r1 into r0.
  }else{
    uint16_t r2 = instr & 0x7; // copies last 3 bits and adds to r1 and puts into r0
    reg[r0] = reg[r1]+ reg[r2];
  }
  update_flags(r0);
  return;
}

void And(uint16_t instr){
  uint16_t r0 = (instr >> 9) & 0x7;
  uint16_t r1 = (instr >> 6) & 0x7;
  uint16_t imm5_flag = (instr >> 5) & 0x1;
  if (imm5_flag){
    uint16_t imm5  = sign_extend(instr & 0x1F,5);
    reg[r0] = reg[r1] & imm5;
  }else{
    uint16_t r2 = instr & 0x7;
    reg[r0] = reg[r1] & reg[r2];
  }
  update_flags(r0);
  return;
}

void Not(uint16_t instr){
 uint16_t r0 = (instr >> 9) & 0x7;
 uint16_t r1 = (instr >> 6) & 0x7;
 reg[r0] = ~reg[r1];
update_flags(r0);
}

void Branch(uint16_t instr){
  uint16_t PCoffest = sign_extend(instr & 0x1FF,9);
  uint16_t flags = (instr >> 9) & 0x7;
  if (reg[R_COND] & flags) {
    reg[R_PC] += PCoffest;
  }
  return;
}
void Jump(uint16_t instr){
  uint16_t r0 = (instr >> 6) & 0x7;
  reg[R_PC] = reg[r0];
  return;
}

void Jsr(uint16_t instr){
reg[R_R7] = reg[R_PC];
uint16_t PC_offset_flag = (instr >> 11) & 0x1;
  if (PC_offset_flag) {
    uint16_t PC_offset = sign_extend(instr & 0x7FF,11);
    reg[R_PC] += PC_offset;
  }else{
    uint16_t r1 = (instr >> 6) & 0x7;
    reg[R_PC] = reg[r1];
  }
}

void load(uint16_t instr){
uint16_t r0 = (instr >> 9) & 0x7;
uint16_t PCoffest = sign_extend(instr & 0x1FF,9);
reg[r0] = mem_read(reg[R_PC] + PCoffest);
  update_flags(r0);
  return;
}

void LDI(uint16_t instr){
uint16_t r0 = (instr >> 9) & 0x7;//grabs the register from bits 11-9 from assembly code
uint16_t PCoffset = sign_extend(instr & 0x1FF,9);//grabs the PCoffset from rest of assembly.
// under this adds the PCoffest to the program counter to get the location of the info to send to the register.
reg[r0] = mem_read(mem_read(reg[R_PC] + PCoffset));// works kinda like a dereference
update_flags(r0);
  return;
}

void LDR(uint16_t instr){
 uint16_t r0 = (instr >> 9) & 0x7;
 uint16_t r1 = (instr >> 6) & 0x7;
 uint16_t offset = sign_extend(instr & 0x3F,6);

 reg[r0] = mem_read(reg[r1] + offset);
 update_flags(r0);
  return;
}

void LEA(uint16_t instr){
uint16_t r0 = (instr >> 9) & 0x7;
uint16_t offset = sign_extend(instr & 0x1FF,9);
  reg[r0] = reg[R_PC]+offset;
  update_flags(r0);
  return;
}
void ST(uint16_t instr){
uint16_t r0 = (instr >> 9) & 0x7;
uint16_t offset = sign_extend(instr & 0x1FF,9);
mem_write(reg[R_PC]+offset, reg[r0]);
return;
}

void STI(uint16_t instr){
uint16_t r0 = (instr >> 9) & 0x7;
uint16_t offset = sign_extend(instr & 0x1FF,9);
mem_write(mem_read(reg[R_PC]+offset),reg[r0]);
  return;
}

void STR(uint16_t instr){
  uint16_t r0 = (instr >> 9) & 0x7;
  uint16_t r1 = (instr >> 6) & 0x7;
  uint16_t offset6 = sign_extend(instr & 0x3F,6);
  mem_write (reg[r1]+offset6, reg[r0]);
  return;
}
bool TRAP(uint16_t instr){
  bool running = true;
 reg[R_R7] = reg[R_PC];
  
  switch (instr & 0xFF) {
    case TRAP_GETC:
      reg[R_R0] = (uint16_t)getchar();
      update_flags(R_R0);
      break;

    case TRAP_OUT:
      break;

    case TRAP_PUTS:
      uint16_t* c = memory + reg[R_R0];
      while(*c){
        putc((char)*c,stdout);
        c++;
      }
      fflush(stdout);
      break;

    case TRAP_IN: 
      printf("Enter a character: ");
      char thing = getchar();
      putc(thing,stdout);
      fflush(stdout);
      reg[R_R0] = (uint16_t)thing;
      update_flags(R_R0);
      break;
    case TRAP_PUTSP:
     uint16_t* d = memory + reg[R_R0];
      while(*d){
        char char1 = (*d) & 0xFF;
        putc(char1,stdout);
        char char2 = (*d) >> 8;
        if(char2){
          putc(char2,stdout);
        }
        d++;
      }
      fflush(stdout);
      break;

    case TRAP_HALT: 
      puts("HALT!");
      fflush(stdout);
      running = false;
      break;

  }
  return running;
}

