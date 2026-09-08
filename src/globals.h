#pragma once
#include <cstdint>
#include <Windows.h>

extern "C"
{
    extern bool godmode_flag;
    extern bool ohk_flag;
    extern DWORD moduleBase;
    extern DWORD JumpBack0;
    
    void Godmode_OHK(); // Declare the Godmode ASM function
}