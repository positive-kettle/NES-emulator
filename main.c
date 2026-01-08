#include "main.h"

char * FILENAME = "4_TheStack.nes";


ushort ProgramCounter;
ushort addressBus;
//registers
//char and bitwise
byte A;
//status register: C Z I D O N
bool SR[6] = { false };
//indexing and counting
byte X;
byte Y;

//stack pointer
byte SP;

//setting up le memorie
byte RAM[0x800];
byte ROM[0x8000];
bool CPU_running = true;
int cycles = 0;

//temps
byte Temp;
byte Temp_Low;
byte Temp_High;


typedef void (*Handler)();
Handler op_table[0xFF];

int main() {
    struct Emulator emulator;
    emulator.filepath = malloc(sizeof(FILENAME));
    strcpy(emulator.filepath, FILENAME);
    Reset(emulator);
    return 0;
}

long get_file_size(FILE * fptr) {
    fseek(fptr, 0, SEEK_END);
    long size = ftell(fptr);
    fseek (fptr, 0, SEEK_SET); //reset pointer
    return size;
}

static void copy(char * sourceArray, char * destinationArray, int length) {
    int numBytes = length*sizeof(sourceArray[0]);
    for (int i = 0; i <= numBytes; i++) {
        destinationArray[i] = sourceArray[i];
    }
}

static void copyRange(char * sourceArray,int sourceIndex, char * destinationArray, int destinationIndex, int length) {
    for (int i = 0; i <= length; i++) {
        destinationArray[destinationIndex+i] = sourceArray[sourceIndex+i];
    }
}

byte * ReadAllBytes(char filepath[]) {
    FILE *fptr = fopen(filepath, "rb");
    if (fptr == NULL) {
        printf("Error opening file\n");
        fclose(fptr);
        exit(1);
    }

    long file_size = get_file_size(fptr);
    byte * buffer = malloc(file_size);
    if (buffer == NULL) {
        printf("Malloc failed\n");
        fclose(fptr);
        exit(1);
    }

    size_t bytes_read = fread(buffer, 1, file_size, fptr);
    if (bytes_read != file_size) {
        printf("Error reading file\n");
        fclose(fptr);
        exit(1);
    }

    return buffer;
}

byte Read(ushort Address) {
        if (Address < 0x8000) {
            //TODO: handle mirroring
            /*if (Address >= 0x800) {
                unsigned char hex = Address / 0x800;
                Address -= (hex-1)*800;
            }*/
            if (Address < 0x800) {
                return RAM[Address];
            }    
        }
        else if (Address >= 0x8000) {
            return ROM[Address-0x8000];
        }
        
    }

void Reset(struct Emulator e) {
    byte * HeaderedROM = ReadAllBytes(e.filepath);
    byte * Header = malloc(sizeof(byte) * 16);
    copyRange(HeaderedROM, 0x10, ROM, 0, 0x8000); 
    copy(HeaderedROM, Header, 0x10);
    setup_jump();
    //initializing shit
    byte PCL = Read(0xFFFC); //low
    byte PCH = Read(0xFFFD); //high
    ProgramCounter = (ushort)((PCH * 0x100) + PCL);
    SR[2] = true;
    SP = 0xFD;


    //lets a go
    Run();
}

void Run() {
    while (CPU_running) {
        Emulate_CPU();
    }
    printf("A: %x X: %x Y: %x\n", A, X, Y);
    printf("%x %x %x\n", RAM[0x0000], RAM[0x0002], RAM[0x0550]);
}

int branch(int Temp) {
    int signedVal = Temp;
    if (signedVal > 127) {
        signedVal = -256;
    }
    ushort oldPC = ProgramCounter;
    ProgramCounter = (ushort)(ProgramCounter+signedVal);

    if (abs(ProgramCounter - oldPC) > 255) {
        return 4;
    }
    else {
        return 3;
    }
}

//WRITE TO MEMORY - only on RAM
void Write(ushort Address, byte Value) {
    //write VALUE to ADDRESS
    RAM[Address] = Value;
}

void Push(byte Value)
{
    //store and decrement SP
    Write((ushort)(0x100 + SP), Value);
    SP--;
}

byte Pull()
{
    //read from stack, increment SP
    SP++;
    Temp = Read((ushort)(0x100 + SP));
    return Temp;
}

void ReadOperands_Abs() {
    addressBus = Read(ProgramCounter++);
    addressBus = (ushort)(Read(ProgramCounter++) << 8 | addressBus);
}

void ReadOperands_Zrp() {
    addressBus = Read(ProgramCounter++);
}

void Op_ASL(ushort Address, byte Input) {
    SR[0] = Input >= 0x80;
    Input << 1;
    Write(Address, Input);
    SR[1] = Input == 0x00;
    SR[5] = Input >= 0x80;
}


void Op_LSR(ushort Address, byte Input) {
    SR[0] = Input >= 0x80;
    Input >> 1;
    Write(Address, Input);
    SR[1] = Input == 0x00;
    SR[5] = Input >= 0x80;
}

void Op_ROL(ushort Address, byte Input) {
    bool fc = Input >= 0x80;
    Input << 1;
    if (fc) {
        Input |= 1;
    }
    Write(Address, Input);
    SR[0] = fc;
    SR[1] = Input == 0x00;
    SR[5] = Input >= 0x80;
}

void Op_ROR(ushort Address, byte Input) {
    bool fc = Input >= 0x80;
    Input >> 1;
    if (fc) {
        Input |= 1;
    }
    Write(Address, Input);
    SR[0] = fc;
    SR[1] = Input == 0x00;
    SR[5] = Input >= 0x80;
}

void Op_INC(ushort Address, byte Input) {
    Input++;
    Write(Address, Input);
    SR[5] = Input >= 0x80;
    SR[1] = Input == 0;
}

void Op_DEC(ushort Address, byte Input) {
    Input--;
    Write(Address, Input);
    SR[5] = Input >= 0x80;
    SR[1] = Input == 0;
}

void Op_ORA(byte Input) {
    A |= Input;
    SR[5] = A >= 0x80;
    SR[1] = A == 0;
}

void Op_ANDA(byte Input) {
    A &= Input;
    SR[5] = A >= 0x80;
    SR[1] = A == 0;
}

void Op_EORA(byte Input) {
    A ^= Input;
    SR[5] = A >= 0x80;
    SR[1] = A == 0;
}

void Op_ADC(byte Input) {
    int S = A + Input + SR[0];
    SR[0] = S > 0xFF;
    SR[4] = (~(A^Input)&(A^S)&0x80) != 0;
    A = (byte)S;
    SR[5] = A >= 0x80;
    SR[1] = A == 0;
}

void Op_SBC(byte Input) {
    int R = A - Input - !SR[0];
    SR[0] = R >= 0;
    SR[4] = ((A&Input)&(A^R)&0x80) != 0;
    A = (byte)R;
    SR[5] = A >= 0x80;
    SR[1] = A == 0;
}

void Op_CMP(byte Input) {
    SR[1] = A == Input;
    SR[5] = (A < Input)||((A - Input) >= 0x80);
    SR[0] = A >= Input;
}

void Op_CPX(byte Input) {
    SR[1] = X == Input;
    SR[5] = (X < Input)||((X - Input) >= 0x80);
    SR[0] = X >= Input;
}

void Op_CPY(byte Input) {
    SR[1] = Y == Input;
    SR[5] = (Y < Input)||((Y - Input) >= 0x80);
    SR[0] = Y >= Input;
}

void HLT() { //02
    CPU_running = false;
}

//LOAD
void LDY() { //A0
    Y = Read(ProgramCounter++);
    SR[1] = Y == 0;
    SR[5] = Y > 127;
    cycles = 2;
}

void LDX() { //A2
    X = Read(ProgramCounter++);
    SR[1] = X == 0;
    SR[5] = X > 127;
}

void LDAZ() { //A5
    Temp = Read(ProgramCounter++);
    Write(Read(Temp), A);
    cycles = 3;
}

void LDA() { //A9
    A = Read(ProgramCounter++);
    SR[1] = A == 0;
    SR[5] = A > 127;
    cycles = 2; //fine tune later
}

void LDAA() { //AD
    Temp_Low = Read(ProgramCounter++);
    Temp_High = Read(ProgramCounter++);
    byte T = Read((ushort)(Temp_High*256 + Temp_Low));
    Write(T, A);
    cycles = 4;
}

//STORE

void STYZ() { //84
    Temp = Read(ProgramCounter++);
    Write(Temp, Y);
    cycles = 3;
}

void STAZ() { //85
    Temp = Read(ProgramCounter++);
    Write(Temp, A);
    cycles = 3;
}

void STXZ() { //86
    Temp = Read(ProgramCounter++);
    Write(Temp, X);
    cycles = 3;
}

void STYA() { //8C
    Temp_Low = Read(ProgramCounter++);
    Temp_High = Read(ProgramCounter++);
    Write((ushort)(Temp_High*256 + Temp_Low), Y);
    cycles = 4;
}

void STAA() { //8D
    Temp_Low = Read(ProgramCounter++);
    Temp_High = Read(ProgramCounter++);
    Write((ushort)(Temp_High*256 + Temp_Low), A);
    cycles = 4;
}

void STXA() { //8E
    Temp_Low = Read(ProgramCounter++);
    Temp_High = Read(ProgramCounter++);
    Write((ushort)(Temp_High*256 + Temp_Low), X);
    cycles = 4;
}

//BRANCHES

void BNE() { //D0
    Temp = Read(ProgramCounter++);
    if (!SR[1]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BEQ() { //F0
    Temp = Read(ProgramCounter++);
    if (SR[1]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BMI() { //30
    Temp = Read(ProgramCounter++);
    if (SR[5]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BPL() { //10 
    Temp = Read(ProgramCounter++);
    if (!SR[5]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BVC() { //50 
    Temp = Read(ProgramCounter++);
    if (!SR[4]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BVS() { //70
    Temp = Read(ProgramCounter++);
    if (!SR[4]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BCC() { //90 
    Temp = Read(ProgramCounter++);
    if (!SR[0]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

void BCS() { //B0 
    Temp = Read(ProgramCounter++);
    if (!SR[0]) {
        cycles = branch(Temp);
    }
    else {
        cycles = 2;
    }
}

//STACK

void PHA() { //48
    Push(A);
    cycles = 3;
}

void PLA() { //68
    A = Pull();
    SR[1] = A == 0;
    SR[5] = A >= 0x80;
    cycles = 4;
}

//SUBROUTINES

void JSR() { //20
    Temp_Low = Read(ProgramCounter++);
    Temp_High = Read(ProgramCounter);
    Push((byte)(ProgramCounter/256));
    Push((byte)ProgramCounter);
    ProgramCounter = (ushort)(Temp_High*256 + Temp_Low);
    cycles = 6;
}

void RTS() { //60
    Temp_Low = Pull();
    Temp_High = Pull();
    ProgramCounter = (ushort)(Temp_High*256 + Temp_Low);
    ProgramCounter++;
    cycles = 6;
}

void JMP() { //4C
    Temp_Low = Read(ProgramCounter++);
    Temp_High = Read(ProgramCounter++);
    ProgramCounter = (ushort)(Temp_High*256 + Temp_Low);
    cycles = 3;
}

//INC-DEC
void INX() { //E8
    X++;
    SR[1] = X == 0;
    SR[5] = X >= 0x80;
    cycles = 2;
}

void DEX() { //CA
    X--;
    SR[1] = X == 0;
    SR[5] = X >= 0x80;
    cycles = 2;
}

void INY() { //C8
    Y++;
    SR[1] = Y == 0;
    SR[5] = Y >= 0x80;
    cycles = 2;
}

void DEY() { //88
    Y--;
    SR[1] = Y == 0;
    SR[5] = Y >= 0x80;
    cycles = 2;
}

//TRANSFER

void TAX() { //AA
    X = A;
    SR[1] = X == 0;
    SR[5] = X >= 80;
    cycles = 2;
}

void TXA() { //8A
    A = X;
    SR[1] = A == 0;
    SR[5] = A >= 80;
    cycles = 2;
}

void TAY() { //A8
    Y = A;
    SR[1] = Y == 0;
    SR[5] = Y >= 80;
    cycles = 2;
}

void TYA() { //98
    A = Y;
    SR[1] = A == 0;
    SR[5] = A >= 80;
    cycles = 2;
}

void TXS() { //9A
    SP = A;
    cycles = 2;
}

void TSX() { //BA
    A = SP;
    SR[1] = A == 0;
    SR[5] = A >= 80;
    cycles = 2;
}

void SEC() { //38
    SR[0] = true;
    cycles = 2;
}

void CLC() {
    SR[0] = false;
    cycles = 2;
}

void CLV() {
    SR[4] = false;
    cycles = 2;
}

void SEI() {
    SR[2] = true;
    cycles = 2;
}

void CLI() {
    SR[2] = false;
    cycles = 2;
}

void SED() {
    SR[3] = true;
    cycles = 2;
}

void CLD() {
    SR[3] = false;
    cycles = 2;
}

void NOP() {
    cycles = 2;
}

//PROC MOVING

void PHP() { //08
    Temp = 0;
    Temp += (byte)(SR[0] ? 1 : 0);
    Temp += (byte)(SR[1] ? 2 : 0);
    Temp += (byte)(SR[2] ? 4 : 0);
    Temp += (byte)(SR[3] ? 8 : 0);
    printf("%d %d\n", Temp, SR[0] + SR[1] + SR[2] + SR[3]); //can i do it more elegantly?
    Temp += 0x30;
    Temp += (byte)(SR[4] ? 64 : 0);
    Temp += (byte)(SR[5] ? 128 : 0);
    Push(Temp);
    cycles = 3;
}

void PLP() { //28
    Temp = Pull();
    SR[0] = (Temp & 1) != 0;
    SR[1] = (Temp & 2) != 0;
    SR[2] = (Temp & 4) != 0;
    SR[3] = (Temp & 8) != 0;
    SR[4] = (Temp & 64) != 0;
    SR[5] = (Temp & 128) != 0;
    cycles = 3;
}

//SHIFTS
void ASL() { // 0A
    SR[0] = A > 127;
    A <<= 1;
    SR[1] = A == 0;
    SR[5] = A > 127;
    cycles = 2;
}


void ASLA() { //0E
    ReadOperands_Abs();
    Op_ASL(addressBus, Read(addressBus));
    cycles = 6;
}

void ASLZ() { //06
    ReadOperands_Zrp();
    Op_ASL(addressBus, Read(addressBus));
    cycles = 5;
}

void LSR() { //4A
    //Logical shift right
    SR[0] = A > 127;
    A >>= 1;
    SR[1] = A == 0;
    SR[5] = A > 127;
    cycles = 2;
}

void LSRZ() { //46
    ReadOperands_Zrp();
    Op_LSR(addressBus, Read(addressBus));
    cycles = 5;
}

void LSRA() { //4E
    ReadOperands_Abs();
    Op_LSR(addressBus, Read(addressBus));
    cycles = 6;
}

void ROL() { //2A
    bool fc = A >= 0x80;
    A << 1;
    if (fc) {
        A |= 1;
    }
    SR[0] = fc;
    SR[1] = A == 0x00;
    SR[5] = A >= 0x80;
}

void ROLA() { //2E
    ReadOperands_Abs();
    Op_ROL(addressBus, Read(addressBus));
    cycles = 6;
}

void ROLZ() { //26
    ReadOperands_Zrp();
    Op_ROL(addressBus, Read(addressBus));
    cycles = 5;
}

void ROR() { //6A
    bool fc = A >= 0x80;
    A >> 1;
    if (fc) {
        A |= 1;
    }
    SR[0] = fc;
    SR[1] = A == 0x00;
    SR[5] = A >= 0x80;
}

void RORA() { //66
    ReadOperands_Abs();
    Op_ROR(addressBus, Read(addressBus));
    cycles = 6;
}

void RORZ() { //6E
    ReadOperands_Zrp();
    Op_ROR(addressBus, Read(addressBus));
    cycles = 5;
}

//INC and DEC

void INCA() { //EE
    ReadOperands_Abs();
    Op_INC(addressBus, Read(addressBus));
    cycles = 6;
}

void INCZ() { //E6
    ReadOperands_Zrp();
    Op_INC(addressBus, Read(addressBus));
    cycles = 5;
}

void DECA() { //CE
    ReadOperands_Abs();
    Op_DEC(addressBus, Read(addressBus));
    cycles = 6;
}

void DECZ() { //C6
    ReadOperands_Zrp();
    Op_DEC(addressBus, Read(addressBus));
    cycles = 5;
}

//OR

void ORI() { //09
    Temp = Read(ProgramCounter++);
    Op_ORA(Temp);
    cycles = 2;
}

void ORA() { //0D
    ReadOperands_Abs();
    Op_ORA(Read(addressBus));
    cycles = 4;
}

void ORZ() { //05
    ReadOperands_Zrp();
    Op_ORZ(Read(AddressBus));
    cycles = 3;
}

void ANDI() { //29
    Temp = Read(ProgramCounter++);
    Op_ANDA(Temp);
    cycles = 2;
}

void ANDA() { //2D
    ReadOperands_Abs();
    Op_ANDA(Read(addressBus));
    cycles = 4;
}

void ANDZ() { //25
    ReadOperands_Zrp();
    Op_ANDA(Read(addressBus));
    cycles = 3;
}

void EORI() { //49
    Temp = Read(ProgramCounter++);
    Op_EORA(Temp);
    cycles = 2;
}

void EORA() { //4D
    ReadOperands_Abs();
    Op_EORA(Read(addressBus));
    cycles = 4;
}

void EORZ() { //45
    ReadOperands_Zrp();
    Op_EORA(Read(addressBus));
    cycles = 3;
}

//WITH CARRY
void ADCI() { //69
    Temp = Read(ProgramCounter++);
    Op_ADC(Temp);
    cycles = 2;
}

void ADCA() { //6D
    ReadOperands_Abs();
    Op_ADC(Read(addressBus));
    cycles = 4;
}

void ADCZ() { //65
    ReadOperands_Zrp();
    Op_ADC(Read(addressBus));
    cycles = 3;
}

void SBCI() { //E9
    Temp = Read(ProgramCounter++);
    Op_ADC(Temp);
    cycles = 2;
}

void SBCA() { //ED
    ReadOperands_Adc();
    Op_ADC(Read(addressBus));
    cycles = 4;
}

void SBCZ() { //E5
    ReadOperands_Zrp();
    Op_ADC(Read(addressBus));
    cycles = 3;
}

//CMP
void CMPI() { //C9
    Temp = Read(ProgramCounter++);
    Op_CMP(Temp);
    cycles = 2;
}

void CMPZ() { //C5
    ReadOperands_Zrp();
    Op_CMP(Read(addressBus));
    cycles = 3;
}

void CMPA() { //CD
    ReadOperands_Abs();
    Op_CMP(Read(addressBus));
    cycles = 4;
}


void setup_jump() {

    //HALT
    op_table[0x02] = &HLT;
    //ASL
    op_table[0x06] = &ASLZ;
    op_table[0x0A] = &ASL;
    op_table[0x0E] = &ASLA;
    //JSR
    op_table[0x20] = &JSR;
    //ROL
    op_table[0x26] = &ROLZ;
    op_table[0x2A] = &ROL;
    op_table[0x2E] = &ROLA;

    //RTS
    op_table[0x60] = &RTS;
    op_table[0x4C] = &JMP;
    //STACK
    op_table[0x48] = &PHA;
    op_table[0x68] = &PLA;
    //STORE
    op_table[0x84] = &STYZ;
    op_table[0x85] = &STAZ;
    op_table[0x86] = &STXZ;
    op_table[0x8C] = &STYA;
    op_table[0x8D] = &STAA;
    op_table[0x8E] = &STXA;
    //LOAD
    op_table[0xA0] = &LDY;
    op_table[0xA2] = &LDX;
    op_table[0xA5] = &LDAZ;
    op_table[0xA9] = &LDA;
    op_table[0xAD] = &LDAA;
    //BRANCHES
    op_table[0x10] = &BPL;
    op_table[0x30] = &BMI;
    op_table[0x50] = &BVC;
    op_table[0x70] = &BVS;
    op_table[0x90] = &BCC;
    op_table[0xB0] = &BCS;
    op_table[0xD0] = &BNE;
    op_table[0xF0] = &BEQ;
    //INC-DEC
    op_table[0xE8] = &INX;
    op_table[0xCA] = &DEX;
    op_table[0xC8] = &INY;
    op_table[0x88] = &DEY;
    //TRANSFER
    op_table[0xAA] = &TAX;
    op_table[0x8A] = &TXA;
    op_table[0xA8] = &TAY;
    op_table[0x98] = &TYA;
    op_table[0x9A] = &TXS;
    op_table[0xBA] = &TSX;
    //SETTING
    op_table[0x38] = &SEC;
    op_table[0x18] = &CLC;
    op_table[0xB8] = &CLV;
    op_table[0x78] = &SEI;
    op_table[0x58] = &CLI;
    op_table[0xF8] = &SED;
    op_table[0xD8] = &CLD;
    //NOP
    op_table[0xEA] = &NOP;
    //PROC MOVING
    op_table[0x08] = &PHP;
    op_table[0x28] = &PLP;
    //SHIFT / ROTATE
    op_table[0x0A] = &ASL;
    op_table[0x0E] = &ASLA;
    op_table[0x06] = &ASLZ;
    op_table[0x4A] = &LSR;
    op_table[0x4E] = &LSRA;
    op_table[0x46] = &LSRZ;
    op_table[0x2A] = &ROL;
    op_table[0x2E] = &ROLA;
    op_table[0x26] = &ROLZ;
    op_table[0x6A] = &ROR;
    op_table[0x6E] = &RORA;
    op_table[0x66] = &RORZ;
    //INC and DEC
    op_table[0xEE] = &INCA;
    op_table[0xE6] = &INCZ;
    op_table[0xCE] = &DECA;
    op_table[0xC6] = &DECZ;
}

void Emulate_CPU() {
    byte opcode = Read(ProgramCounter);
    ProgramCounter++;
    
    //use jump table
    op_table[opcode]();
}
