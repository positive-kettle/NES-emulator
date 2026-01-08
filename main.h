#ifndef HEADER_LOADED
    #define HEADER_LOADED

    #include <stdio.h>
    #include <stdarg.h>
    #include <string.h>
    #include <unistd.h.>
    #include <stdbool.h>
    #include <stdlib.h>

    //defining variable names
    typedef unsigned short ushort;
    typedef unsigned char byte;


    void Reset();
    byte Read(ushort Address);
    void Run();
    void Emulate_CPU();
    static void copy(char * sourceArray, char * destinationArray, int length);
    static void copyRange(char * sourceArray,int sourceIndex, char * destinationArray, int destinationIndex, int length);
    byte * ReadAllBytes(char filepath[]);
    void Write(ushort Address, byte Value);
    int branch(int Temp);
    void Push(byte Value);
    byte Pull();
    void setup_jump();
    void Op_ASL(ushort Address, byte Input);
    void ReadOperands_Abs();
    struct Emulator {
        int i;
        char * filepath;
    };

#endif


//C Z I D V N