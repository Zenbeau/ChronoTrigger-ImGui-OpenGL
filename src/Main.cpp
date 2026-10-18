#include "TrainerRenderGate.h"
#define TRAINER_MENU_INPUT_IMPLEMENTATION
#include "TrainerMenuInput.h"
#include "TrainerLog.h"
#include "TrainerNavigation.h"
// Main.cpp : Defines the entry point for the DLL application.
#include "../ext/pch.h"
#include "../ext/imgui/imgui.h"
#include "../ext/libmem.hpp"
#include "../ext/MinHook/minhook.h"
#include <GL/gl.h>
#include <atomic>
#pragma comment(lib, "opengl32.lib")
#include "../ext/imgui/imgui_impl_opengl3.h"
#include "../ext/imgui/imgui_impl_win32.h"
#include "../ext/assets/Font.h"
#include <mmsystem.h>  // for playing sounds
#pragma comment(lib, "Winmm.lib")  // for playing sounds
#include <fstream>   // for std::ifstream
#include <string>    // for std::string, std::getline
#include <algorithm> // for std::clamp
#define IMGUI_APPEARANCE_OPENGL3
#include "TrainerLayout.h"
#include "appearance.h"

static FontManager fontManager(nameFont, nameFontSize);

HDC g_HDC;
HWND g_hwnd = NULL;
DWORD moduleBase = (DWORD)GetModuleHandle(NULL);
DWORD libcocos_base = (DWORD)GetModuleHandle(L"libcocos2d.dll");  // Game Speed
HMODULE HModule = NULL;

bool Init_ImGUI = false;
std::atomic<bool> Detach_ImGui{ false };
bool disableAllHotkeys = false;
bool blockHotkeysLast = false;
bool deactivateHomeLast = false;

// boolean checks to avoid 0x8000 hotkeys from spamming
bool num0Last = false, num1Last = false, num2Last = false, num3Last = false, num4Last = false;
bool num5Last = false, num6Last = false, num7Last = false, num8Last = false, num9Last = false;
bool altNum0Last = false, altNum1Last = false, altNum2Last = false;
bool IsMenuOpen = false;
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
WNDPROC oWndProc = 0;
typedef BOOL(WINAPI* SwapBuffers_t)(HDC hDC);
SwapBuffers_t oSwapBuffers = nullptr;
static LPVOID swapBuffersTarget = nullptr;
static std::atomic_uint activeSwapCallbacks{ 0 };

struct SwapCallbackScope
{
    SwapCallbackScope() { activeSwapCallbacks.fetch_add(1); }
    ~SwapCallbackScope() { activeSwapCallbacks.fetch_sub(1); }
};

//bool cheat_Flag{};

// Infinite Health & One Hit Kill
bool godmode_flag{0};
bool ohk_flag{0};
DWORD JumpBack0{};

// Infinite MP
bool mp_flag{};
//DWORD JumpBack1{};

// Infinite Items
bool items_flag{};
DWORD JumpBack2_0{};
DWORD JumpBack2_1{};

// Fast Level Ups
bool toggle3{};
DWORD JumpBack3{};

// Fast TP (Tech Points)
bool toggle4{};
DWORD JumpBack4{};

// Player Can Always Attack
bool toggle1{};
// Enemy Can't Attack
bool toggle2{};

// Walk Through Walls (Inside)
bool toggle5{};
DWORD JumpBack5_0{};
DWORD JumpBack5_1{};
DWORD conditional_jump0{ moduleBase + 0x178F67 };

// Walk Through Walls (Outside)
bool toggle6{};
DWORD JumpBack6{};
DWORD conditional_jump1{ moduleBase + 0x266399 };

// Infinite Money
bool toggle9{};
static int money_value{};

// Infinite Silver Points
bool toggle8{};
static int silver_points_value{};

// Game Speed
bool toggle7{};

struct SavedTrainerPatch
{
    void* address;
    std::vector<BYTE> original;
};
static std::vector<SavedTrainerPatch> savedTrainerPatches;

bool Hook(void* hookAddress, void* functiona, int len)
{
    if (len < 5) return false;
    DWORD protection;
    if (!TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(hookAddress, len,
        PAGE_EXECUTE_READWRITE, &protection))) return false;

    savedTrainerPatches.push_back({ hookAddress,
        std::vector<BYTE>(static_cast<BYTE*>(hookAddress), static_cast<BYTE*>(hookAddress) + len) });
    memset(hookAddress, 0x90, len);
    const DWORD relativeAddress = (DWORD)functiona - (DWORD)hookAddress - 5;
    *(BYTE*)hookAddress = 0xE9;
    *(DWORD*)((DWORD)hookAddress + 1) = relativeAddress;
    FlushInstructionCache(GetCurrentProcess(), hookAddress, len);
    DWORD temp;
    TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(hookAddress, len, protection, &temp));
    return true;
}

// Keep the literal restoration snapshots at each call site for reference, but
// restore the exact bytes captured before this instance installed its patch.
void setmemory_safe(void* address, void* /*snapshot*/, int /*snapshotLength*/)
{
    for (const auto& patch : savedTrainerPatches)
    {
        if (patch.address != address) continue;
        DWORD protection;
        const SIZE_T length = patch.original.size();
        if (!TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(address, length,
            PAGE_EXECUTE_READWRITE, &protection))) return;
        memcpy(address, patch.original.data(), length);
        FlushInstructionCache(GetCurrentProcess(), address, length);
        DWORD temp;
        TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(address, length, protection, &temp));
        return;
    }
    // A failed/uninstalled hook has no original bytes to restore.
}

namespace mem
{
    uintptr_t FindAddress(uintptr_t ptr, std::vector<unsigned int> offsets)
    {
        uintptr_t address = ptr;
        for (unsigned int i = 0; i < offsets.size(); ++i)
        {
            address = *(uintptr_t*)address;

            if (address == NULL)
            {
                break;
            }

            address += offsets[i];
        }
        return address;
    }
}

bool Is_Player_Check(int index_offset)
{
    if (index_offset <= 0x17F)
    {
        return true;
    }

    return false;
}

bool Is_Enemy_Check(int index_offset)
{
    if (index_offset >= 0x180)
    {
        return true;
    }

    return false;
}

//_declspec(naked) void TestHookCode0()  // my Godmode and One Hit Kill...still don't know why it's not working
//{
//    __asm
//    {
//    newmem:
//        pushf
//        cmp [eax+ecx+0x440], 0  // isPlayer check
//        je Godmode
//        cmp [ohk_flag], 1
//        je ohk
//        jmp code2
//
//    Godmode:
//        cmp [godmode_flag], 0
//        je code2
//        popf
//        mov bx, 999
//        mov [eax + ecx], bx
//        lea ecx, [edi + 04]
//        jmp [JumpBack0]
//
//    ohk:
//        popf
//        mov bx,0
//        mov [eax + ecx], bx
//        lea ecx, [edi + 04]
//        jmp [JumpBack0]
//
//    code2:
//        popf
//    code:
//        mov [eax + ecx], bl
//        lea ecx, [edi + 04]
//        jmp [JumpBack0]
//    }
//}

_declspec(naked) void TestHookCode0()  // Godmode and One Hit Kill_seif
{
    __asm
    {
    newmem:
        pushad
        mov ebp, eax //Copy value of EAX to EBP.
        push ebp //Push the copied value from EAX in the EBP register.
        call Is_Player_Check
        add esp, 0x4
        test al, al
        jne godmode
        cmp byte ptr[ohk_flag], 1
        je ohk
        jmp code2

        godmode:
        cmp byte ptr[godmode_flag], 0
        je code2  //Changed jump label to "code2" because we want to popad before continuing.
        popad  //Moved popad here because you want to restore the registers exactly as what they were before jumping to normal game code or executing instructions from original code (JumpBack0)
        mov dword ptr [eax + ecx + 0x1A], 0
        mov bx, 999
        mov [eax + ecx], bx
        lea ecx, [edi + 04]
        jmp [JumpBack0]

    ohk:
        push ebp //Push the copied value from EAX in the EBP register.
        call Is_Enemy_Check
        add esp, 0x4
        test al, al
        je code2  //Changed jump label to "code2" because we want to popad before continuing.
        popad  //Moved popad here because you want to restore the registers exactly as what they were before jumping to normal game code or executing instructions from original code (JumpBack0)
        mov bx,0
        mov [eax + ecx], bx
        lea ecx, [edi + 04]
        jmp[JumpBack0]

    code2:
        popad
    code:
        mov[eax + ecx], bl
        lea ecx, [edi + 04]
        jmp[JumpBack0]
    }
}

_declspec(naked) void TestHookCode2_0()  // Infinite Items (Outside of Battle)
{
    __asm
    {
    newmem:
        cmp byte ptr[items_flag], 0
        je code
        //mov[ecx], eax
        cmp dword ptr[ecx], 00
        jmp[JumpBack2_0]

    code:
        mov [ecx],eax
        cmp dword ptr[ecx], 00
        jmp [JumpBack2_0]
    }
}

_declspec(naked) void TestHookCode2_1()  // Infinite Items (Battle)
{
    __asm
    {
    newmem:
        cmp byte ptr[items_flag], 0
        je code
        //dec[eax + ecx * 4 + 0x1B674]
        jmp[JumpBack2_1]

    code :
        dec [eax+ecx*4+0x1B674]
        jmp[JumpBack2_1]
    }
}

_declspec(naked) void TestHookCode3()  // Fast Level-Ups
{
    __asm
    {
    newmem:
        cmp byte ptr[toggle3], 0
        je code
        push ebx
        mov ebx, [edx + 0x94]
        mov dword ptr [edx + 0x94], 0
        add eax, ebx
        pop ebx

        add[edx + 0x44], eax
        cmp[edx + 0x44], 0x98967F
        jmp[JumpBack3]

    code:
        add[edx + 0x44], eax
        cmp[edx + 0x44], 0x98967F
        jmp[JumpBack3]
    }
}

_declspec(naked) void TestHookCode4()  // Fast TP (Tech Points)
{
    __asm
    {
    newmem:
        cmp byte ptr[toggle4], 0
        je code
        mov ebx, 0

    code:
        mov[ecx + eax + 0xC8], ebx
        jmp[JumpBack4]
    }
}

_declspec(naked) void TestHookCode5_0()  // Walk Through Walls (Inside 1)
{
    __asm
    {
    newmem:
        pushf
        cmp byte ptr[toggle5], 0
        je code
        mov eax, 1
        mov[ecx + 0x13C], eax
        popf
        jmp[JumpBack5_0]

    code:
        popf
        mov[ecx + 0x13C], eax
        jmp[JumpBack5_0]
    }
}

_declspec(naked) void TestHookCode5_1()  // Walk Through Walls (Inside 2)
{
    __asm
    {
    newmem:
        pushf
        cmp byte ptr[toggle5], 0
        je code
        popf
        jmp [conditional_jump0]
        jmp[JumpBack5_1]

    code:
        popf
        je conditionA
        jmp[JumpBack5_1]

    conditionA:
        jmp [conditional_jump0]
    }
}

_declspec(naked) void TestHookCode6()  // Walk Through Walls (Outside)
{
    __asm
    {
    newmem:
        pushf
        cmp byte ptr[toggle6], 0
        je code
        // jne moduleBase + 0x266399
        and byte ptr[esi + 04], -02
        popf
        jmp[JumpBack6]

    code:
        popf
        jne conditionB
        and byte ptr[esi + 04], -02
        jmp[JumpBack6]

    conditionB:
        jmp [conditional_jump1]
    }
}

float gamespeed_value = 1.0f;

void Alter_GameSpeed()
{
    DWORD old_protect = 0;
    DWORD temp_protect = 0;

    TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, PAGE_READWRITE, &old_protect));
    *(float*)(libcocos_base + 0x49C368) = 1000000.0f * (1.0f / gamespeed_value);
    TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, old_protect, &temp_protect));
}

void Default_GameSpeed()
{
    DWORD old_protect = 0;
    DWORD temp_protect = 0;
    TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, PAGE_READWRITE, &old_protect));
    *(float*)(libcocos_base + 0x49C368) = 1000000.0f;  // Default Game Speed value
    TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, old_protect, &temp_protect));
}

DWORD WINAPI ExitDLL(LPVOID)
{
    // Grace period runs on this exit worker; it does not stall game rendering.
    Sleep(1000);
    while (activeSwapCallbacks.load() != 0) Sleep(10);
    TrainerRenderGate::WaitForCalls();
    TrainerInputCapture::Shutdown();
    TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
    TrainerLog::Close();
    FreeLibraryAndExitThread(HModule, 0);
}

void Shutdown()
{
    TrainerMenuInput::SetReady(false);
    IsMenuOpen = false;
    const ULONGLONG teardownStarted = GetTickCount64();
    TrainerLog::Write("Shutdown requested; restoring trainer hooks and rendering state.");
    TrainerInputCapture::Shutdown(); // Restore input before waiting for swap callbacks.
    TrainerLog::Flush();
    fontManager.SaveConfiguration();
    // Godmode & One Hit Kill hook
    DWORD module_address0 = moduleBase + 0x90F85;
    setmemory_safe((void*)module_address0, (BYTE*)"\x88\x1C\x08\x8D\x4F\x04", 6);

    // Infinite Items (Outside of Battle) hook
    DWORD module_address2 = moduleBase + 0xB6565;
    setmemory_safe((void*)module_address2, (BYTE*)"\x89\x01\x83\x39\x00", 5);

    // Infinite Items (Battle) hook
    DWORD module_address2_1 = moduleBase + 0x4ACE3;
    setmemory_safe((void*)module_address2_1, (BYTE*)"\xFF\x8C\x88\x74\xB6\x01\x00", 7);

    // Fast Level-Ups hook
    DWORD module_address3 = moduleBase + 0x94E23;
    setmemory_safe((void*)module_address3, (BYTE*)"\x01\x42\x44\x81\x7A\x44\x7F\x96\x98\x00", 10);

    // Fast TP (Tech Points) hook
    DWORD module_address4 = moduleBase + 0xAC2A0;
    setmemory_safe((void*)module_address4, (BYTE*)"\x89\x9C\x01\xC8\x00\x00\x00", 7);

    // Walk Through Walls (Inside 1) hook
    DWORD module_address5 = moduleBase + 0x1737D7;
    setmemory_safe((void*)module_address5, (BYTE*)"\x89\x81\x3C\x01\x00\x00", 6);
    // Walk Through Walls (Inside 2) hook
    DWORD module_address6 = moduleBase + 0x178DC7;
    setmemory_safe((void*)module_address6, (BYTE*)"\x0F\x84\x9A\x01\x00\x00", 6);

    // Walk Through Walls (Outside) hook
    DWORD module_address7 = moduleBase + 0x266391;
    setmemory_safe((void*)module_address7, (BYTE*)"\x75\x06\x80\x66\x04\xFE", 6);

    Default_GameSpeed();

    if (Init_ImGUI)
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }

    if (g_hwnd && oWndProc)
        TRAINER_LOG_WIN32("SetWindowLongPtr", SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oWndProc)));
    TRAINER_LOG_STATUS("MH_DisableHook", MH_DisableHook(swapBuffersTarget));
    TrainerRenderGate::RetireAll();
    TrainerLog::Write("Render-thread cleanup completed in %llums.", GetTickCount64() - teardownStarted);
    // The active callback still needs its trampoline to forward this last frame.
    // ExitDLL waits for active callbacks before releasing MinHook.
    HANDLE exitThread = CreateThread(NULL, 0, ExitDLL, NULL, 0, NULL);
    if (exitThread) CloseHandle(exitThread);
}

static void HelpMarker(const char* desc)
{
    ImGui::TextDisabled("(?)");
    if (ImGui::BeginItemTooltip())
    {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(desc);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void PlayToggleSound(bool toggle)
{
    if (toggle)
        PlaySoundA(MAKEINTRESOURCEA(102), HModule, SND_RESOURCE | SND_ASYNC);
    else
        PlaySoundA(MAKEINTRESOURCEA(101), HModule, SND_RESOURCE | SND_ASYNC);
}

static void DeactivateAllCheats()
{
    // Enemy Can't Attack writes a persistent wait value. Release it exactly
    // as the individual checkbox does, preserving the inactive-slot sentinel.
    if (toggle2)
    {
        for (unsigned slot = 0; slot < 8; ++slot)
        {
            const uintptr_t wait = mem::FindAddress(moduleBase + 0x41B4C4,
                { 0x15BA3 - 0xEF3 + 0xC + slot * 4 });
            if (wait && *reinterpret_cast<DWORD*>(wait) != 255)
                *reinterpret_cast<DWORD*>(wait) = 0;
        }
    }

    godmode_flag = ohk_flag = mp_flag = items_flag = false;
    toggle1 = toggle2 = toggle3 = toggle4 = toggle5 = false;
    toggle6 = toggle7 = toggle8 = toggle9 = false;
    Default_GameSpeed();
}

static bool CheatKeyDown(int key)
{
    return !disableAllHotkeys && GetForegroundWindow() == g_hwnd &&
        (GetAsyncKeyState(key) & 0x8000) != 0;
}

BOOL WINAPI hSwapBuffers(HDC hDC)
{
    SwapCallbackScope callbackScope;
    TrainerLog::Callback();
    // Only initialize from a real OpenGL frame owned by this game process.
    HWND frameWindow = WindowFromDC(hDC);
    DWORD windowProcess = 0;
    if (frameWindow) GetWindowThreadProcessId(frameWindow, &windowProcess);
    if (!wglGetCurrentContext() || !IsWindow(frameWindow) || windowProcess != GetCurrentProcessId())
    {
        TRAINER_LOG_BOOL("OpenGL callback has valid context and owned window", false);
        return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));
    }

    g_HDC = hDC;

    if (!Init_ImGUI)
    {
        g_hwnd = frameWindow;
        TrainerLog::Window(g_hwnd);
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        fontManager.LoadFont(io);

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

        ImGui::StyleColorsDark();

        if (!TRAINER_LOG_BOOL("ImGui_ImplWin32_InitForOpenGL", ImGui_ImplWin32_InitForOpenGL(g_hwnd)))
        {
            ImGui::DestroyContext();
            return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));
        }
        if (!TRAINER_LOG_BOOL("ImGui_ImplOpenGL3_Init", ImGui_ImplOpenGL3_Init()))
        {
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));
        }
        SetLastError(0);
        oWndProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(g_hwnd, GWLP_WNDPROC));
        oWndProc = reinterpret_cast<WNDPROC>(TRAINER_LOG_WIN32("SetWindowLongPtr", SetWindowLongPtr(g_hwnd, GWLP_WNDPROC,
            reinterpret_cast<LONG_PTR>(WndProc))));
        if (!oWndProc)
        {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));
        }

        Init_ImGUI = true;
        TrainerMenuInput::SetReady(true);
    }

    if (frameWindow != g_hwnd)
        return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));

    // Hotkeys //
    if (TrainerMenuInput::Pressed() && GetForegroundWindow() == g_hwnd) {
        IsMenuOpen = !IsMenuOpen;
        TrainerLog::Menu(IsMenuOpen);
    }

    const bool blockChord = GetForegroundWindow() == g_hwnd &&
        (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
        (GetAsyncKeyState(VK_MENU) & 0x8000) &&
        (GetAsyncKeyState(VK_HOME) & 0x8000);
    if (blockChord && !blockHotkeysLast)
    {
        disableAllHotkeys = !disableAllHotkeys;
        PlayToggleSound(disableAllHotkeys);
    }
    blockHotkeysLast = blockChord;

    const bool homeDown = (GetAsyncKeyState(VK_HOME) & 0x8000) != 0;
    if (homeDown && !deactivateHomeLast && CheatKeyDown(VK_MENU) &&
        !(GetAsyncKeyState(VK_CONTROL) & 0x8000))
    {
        DeactivateAllCheats();
        PlayToggleSound(false);
    }
    // Latch Home itself so releasing Ctrl from Ctrl+Alt+Home cannot deactivate.
    deactivateHomeLast = homeDown;

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD0)) {
            if (!num0Last) {
                godmode_flag = !godmode_flag;  // Godmode hotkey

                PlayToggleSound(godmode_flag);
                num0Last = true;
            }
        }
        else {
            num0Last = false;
        }
    }
    else {
        num0Last = false;
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD1)) {
            if (!num1Last) {
                ohk_flag = !ohk_flag;  // One Hit Kill hotkey

                PlayToggleSound(ohk_flag);
                num1Last = true;
            }
        }
        else {
            num1Last = false;
        }
    }
    else {
        num1Last = false;
    }

    if (mp_flag)
    {
        DWORD firstcharMP_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA7 });
        DWORD secondcharMP_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA7 + 0x80 });
        DWORD thirdcharMP_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA7 + 0x80 + 0x80 });
        if (firstcharMP_ptr && secondcharMP_ptr && thirdcharMP_ptr)
        {
            *reinterpret_cast<WORD*>(firstcharMP_ptr) = 99;
            *reinterpret_cast<WORD*>(secondcharMP_ptr) = 99;
            *reinterpret_cast<WORD*>(thirdcharMP_ptr) = 99;
        }
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD2)) {
            if (!num2Last) {
                mp_flag = !mp_flag;  // Infinite MP hotkey

                PlayToggleSound(mp_flag);
                num2Last = true;
            }
        }
        else {
            num2Last = false;
        }
    }
    else {
        num2Last = false;
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD3)) {
            if (!num3Last) {
                items_flag = !items_flag;  // Infinite Items (inside and outside of battle) hotkey

                PlayToggleSound(items_flag);
                num3Last = true;
            }
        }
        else {
            num3Last = false;
        }
    }
    else {
        num3Last = false;
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD4)) {
            if (!num4Last) {
                toggle3 = !toggle3;  // Fast Level Ups hotkey

                PlayToggleSound(toggle3);
                num4Last = true;
            }
        }
        else {
            num4Last = false;
        }
    }
    else {
        num4Last = false;
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD5)) {
            if (!num5Last) {
                toggle4 = !toggle4;  // Fast TP (Tech Points) hotkey

                PlayToggleSound(toggle4);
                num5Last = true;
            }
        }
        else {
            num5Last = false;
        }
    }
    else {
        num5Last = false;
    }

    if (toggle1)  // Player Can Always Attack
    {
        DWORD firstchar_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3});
        DWORD secondchar_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x4 });
        DWORD thirdchar_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x8 });

        if (firstchar_wait_ptr && secondchar_wait_ptr && thirdchar_wait_ptr)
        {
            *reinterpret_cast<DWORD*>(firstchar_wait_ptr) = 0;
            *reinterpret_cast<DWORD*>(secondchar_wait_ptr) = 0;
            *reinterpret_cast<DWORD*>(thirdchar_wait_ptr) = 0;
        }
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD6)) {
            if (!num6Last) {
                toggle1 = !toggle1;  // Player Can Always Attack hotkey

                PlayToggleSound(toggle1);
                num6Last = true;
            }
        }
        else {
            num6Last = false;
        }
    }
    else {
        num6Last = false;
    }

    if (toggle2)  // Enemy Can't Attack
    {
        DWORD enemy1_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0xC});
        DWORD enemy2_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x10 });
        DWORD enemy3_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x14 });
        DWORD enemy4_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x18 });
        DWORD enemy5_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x1C });
        DWORD enemy6_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x20 });
        DWORD enemy7_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x24 });
        DWORD enemy8_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x28 });

        if (enemy1_wait_ptr && enemy2_wait_ptr && enemy3_wait_ptr && enemy4_wait_ptr && enemy5_wait_ptr
            && enemy6_wait_ptr && enemy7_wait_ptr && enemy8_wait_ptr)
        {
            if (*(DWORD*)enemy1_wait_ptr != 255)
            {
                *(DWORD*)enemy1_wait_ptr = 100;
            }
            if (*(DWORD*)enemy2_wait_ptr != 255)
            {
                *(DWORD*)enemy2_wait_ptr = 100;
            }
            if (*(DWORD*)enemy3_wait_ptr != 255)
            {
                *(DWORD*)enemy3_wait_ptr = 100;
            }
            if (*(DWORD*)enemy4_wait_ptr != 255)
            {
                *(DWORD*)enemy4_wait_ptr = 100;
            }
            if (*(DWORD*)enemy5_wait_ptr != 255)
            {
                *(DWORD*)enemy5_wait_ptr = 100;
            }
            if (*(DWORD*)enemy6_wait_ptr != 255)
            {
                *(DWORD*)enemy6_wait_ptr = 100;
            }
            if (*(DWORD*)enemy7_wait_ptr != 255)
            {
                *(DWORD*)enemy7_wait_ptr = 100;
            }
            if (*(DWORD*)enemy8_wait_ptr != 255)
            {
                *(DWORD*)enemy8_wait_ptr = 100;
            }
        }
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD7)) {
            if (!num7Last) {
                toggle2 = !toggle2;  // Enemy Can't Attack hotkey

                if (!toggle2)
                {
                    DWORD enemy1_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0xC });
                    DWORD enemy2_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x10 });
                    DWORD enemy3_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x14 });
                    DWORD enemy4_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x18 });
                    DWORD enemy5_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x1C });
                    DWORD enemy6_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x20 });
                    DWORD enemy7_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x24 });
                    DWORD enemy8_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x28 });

                    if (enemy1_wait_ptr && enemy2_wait_ptr && enemy3_wait_ptr && enemy4_wait_ptr && enemy5_wait_ptr
                        && enemy6_wait_ptr && enemy7_wait_ptr && enemy8_wait_ptr)
                    {
                        if (*(DWORD*)enemy1_wait_ptr != 255)
                        {
                            *(DWORD*)enemy1_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy2_wait_ptr != 255)
                        {
                            *(DWORD*)enemy2_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy3_wait_ptr != 255)
                        {
                            *(DWORD*)enemy3_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy4_wait_ptr != 255)
                        {
                            *(DWORD*)enemy4_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy5_wait_ptr != 255)
                        {
                            *(DWORD*)enemy5_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy6_wait_ptr != 255)
                        {
                            *(DWORD*)enemy6_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy7_wait_ptr != 255)
                        {
                            *(DWORD*)enemy7_wait_ptr = 0;
                        }
                        if (*(DWORD*)enemy8_wait_ptr != 255)
                        {
                            *(DWORD*)enemy8_wait_ptr = 0;
                        }
                    }
                }
                PlayToggleSound(toggle2);
                num7Last = true;
            }
        }
        else {
            num7Last = false;
        }
    }
    else {
        num7Last = false;
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD8)) {
            if (!num8Last) {
                toggle5 = !toggle5;  // Walk Through Walls (Inside) hotkey

                PlayToggleSound(toggle5);
                num8Last = true;
            }
        }
        else {
            num8Last = false;
        }
    }
    else {
        num8Last = false;
    }

    if (!(CheatKeyDown(VK_MENU)))
    {
        if (CheatKeyDown(VK_NUMPAD9)) {
            if (!num9Last) {
                toggle6 = !toggle6;  // Walk Through Walls (Outside) hotkey

                PlayToggleSound(toggle6);
                num9Last = true;
            }
        }
        else {
            num9Last = false;
        }
    }
    else {
        num9Last = false;
    }

    if (toggle9)
    {
        uintptr_t money_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x1A24 });
        *(int*)money_ptr = money_value;
    }

    if (CheatKeyDown(VK_MENU))
    {
        if (CheatKeyDown(VK_NUMPAD0)) {
            if (!altNum0Last) {
                uintptr_t money_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x1A24 });
                if (money_ptr)  // check if null ptr
                {
                    money_value = *(int*)money_ptr;
                }

                toggle9 = !toggle9;  // Infinite Money hotkey

                PlayToggleSound(toggle9);
                altNum0Last = true;
            }
        }
        else {
            altNum0Last = false;
        }
    }
    else {
        altNum0Last = false;
    }

    if (toggle8)
    {
        uintptr_t SilverPts_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x28, 0x8D8 });
        *(int*)SilverPts_ptr = silver_points_value;
    }

    if (CheatKeyDown(VK_MENU))
    {
        if (CheatKeyDown(VK_NUMPAD1)) {
            if (!altNum1Last) {
                uintptr_t SilverPts_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x28, 0x8D8 });
                if (SilverPts_ptr)  // check if null ptr
                {
                    silver_points_value = *(int*)SilverPts_ptr;
                }

                toggle8 = !toggle8;  // Infinite Silver Points hotkey

                PlayToggleSound(toggle8);
                altNum1Last = true;
            }
        }
        else {
            altNum1Last = false;
        }
    }
    else {
        altNum1Last = false;
    }

    if (CheatKeyDown(VK_MENU))
    {
        if (CheatKeyDown(VK_NUMPAD2)) {
            if (!altNum2Last) {
                toggle7 = !toggle7;  // Game Speed hotkey

                PlayToggleSound(toggle7);
                altNum2Last = true;
            }
        }
        else {
            altNum2Last = false;
        }
    }
    else {
        altNum2Last = false;
    }

    if (toggle7)
        Alter_GameSpeed();
    else
        Default_GameSpeed();

    if (Init_ImGUI)
    {
        ImGuiIO& io = ImGui::GetIO();
        fontManager.UpdateFont(io);

        ImGui_ImplOpenGL3_NewFrame();
        TrainerNavigation::Configure(IsMenuOpen, g_hwnd);
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        if (TrainerNavigation::ShouldToggleMenu(g_hwnd))
        {
            IsMenuOpen = !IsMenuOpen;
            TrainerLog::Menu(IsMenuOpen);
        }
        TrainerInputCapture::Update(IsMenuOpen, g_hwnd);

        //ImGui::GetIO().MouseDrawCursor = IsMenuOpen;
        //ImGui::GetIO().WantCaptureMouse = true;

        if (IsMenuOpen)
        {
            ImGui::SetNextWindowSize(ImVec2(1000, 1000), ImGuiCond_FirstUseEver);

            const int appearanceStyleColorCount = fontManager.PushStyleColors();
            ImGuiStyle* style = &ImGui::GetStyle();
            style->WindowTitleAlign = ImVec2(0.5, 0.5);

            if (ImGui::Begin("Chrono Trigger (ImGui Trainer)", NULL, ImGuiWindowFlags_NoCollapse))
            {
                fontManager.PushContentTextColor();

                float defaultHeight = ImGui::GetFrameHeight();
                float scale = fontManager.GetCurrentFontSize() / 35.0f;

                if (ImGui::BeginTabBar("MyTabBar"))
                {
                    if (ImGui::BeginTabItem("Cheats"))
                    {
                        align_text(nullptr, TextAlignment::BeginTab);
                        //ImGui::ToggleButton("Button", &cheat_Flag);

                        align_text("Numpad 0");
                        if (ImGui::Checkbox("Godmode", &godmode_flag))
                        {
                            PlayToggleSound(godmode_flag);
                        }

                        align_text("Numpad 1");
                        if (ImGui::Checkbox("One Hit Kill", &ohk_flag))
                        {
                            PlayToggleSound(ohk_flag);
                        }

                        align_text("Numpad 2");
                        if (ImGui::Checkbox("Infinite MP", &mp_flag))
                        {
                            PlayToggleSound(mp_flag);
                        }

                        align_text("Numpad 3");
                        if (ImGui::Checkbox("Infinite Items", &items_flag))
                        {
                            PlayToggleSound(items_flag);
                        }
                        ImGui::SameLine();
                        HelpMarker("If using outside of battle, exit Inventory Menu and re-open it to refresh");

                        align_text("Numpad 4");
                        if (ImGui::Checkbox("Fast Level Ups", &toggle3))
                        {
                            PlayToggleSound(toggle3);
                        }

                        align_text("Numpad 5");
                        if (ImGui::Checkbox("Fast TP (Tech Points)", &toggle4))
                        {
                            PlayToggleSound(toggle4);
                        }
                        ImGui::SameLine();
                        HelpMarker("Activate then win a maximum of 2 battles for it to take effect");

                        align_text("Numpad 6");
                        if (ImGui::Checkbox("Player Can Always Attack", &toggle1))
                        {
                            PlayToggleSound(toggle1);
                        }

                        align_text("Numpad 7");
                        if (ImGui::Checkbox("Enemy Can't Attack", &toggle2))
                        {
                            if (!toggle2)
                            {
                                DWORD enemy1_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0xC });
                                DWORD enemy2_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x10 });
                                DWORD enemy3_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x14 });
                                DWORD enemy4_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x18 });
                                DWORD enemy5_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x1C });
                                DWORD enemy6_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x20 });
                                DWORD enemy7_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x24 });
                                DWORD enemy8_wait_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x15BA3 - 0xEF3 + 0x28 });

                                if (enemy1_wait_ptr && enemy2_wait_ptr && enemy3_wait_ptr && enemy4_wait_ptr && enemy5_wait_ptr
                                    && enemy6_wait_ptr && enemy7_wait_ptr && enemy8_wait_ptr)
                                {
                                    if (*(DWORD*)enemy1_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy1_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy2_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy2_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy3_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy3_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy4_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy4_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy5_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy5_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy6_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy6_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy7_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy7_wait_ptr = 0;
                                    }
                                    if (*(DWORD*)enemy8_wait_ptr != 255)
                                    {
                                        *(DWORD*)enemy8_wait_ptr = 0;
                                    }
                                }
                            }
                            PlayToggleSound(toggle2);
                        }
                        ImGui::SameLine();
                        HelpMarker("If you find that the enemy (certain bosses) are taking really low damage and your attacks aren't doing much, it's probably because you had this on all the time and need to deactivate this to let an event trigger. The flow of battle should proceed normally after doing that. And you should be able to toggle this back on");

                        align_text("Numpad 8");
                        if (ImGui::Checkbox("Walk Through Walls (Inside)", &toggle5))
                        {
                            PlayToggleSound(toggle5);
                        }

                        align_text("Numpad 9");
                        if (ImGui::Checkbox("Walk Through Walls (Outside)", &toggle6))
                        {
                            PlayToggleSound(toggle6);
                        }

                        DWORD money_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x1A24 });
                        align_text("Alt+Numpad 0");
                        if (ImGui::Checkbox("Money (G)", &toggle9))
                        {
                            if (money_ptr)
                                money_value = *(int*)money_ptr;

                            PlayToggleSound(toggle9);
                        }
                        ImGui::SameLine();

                        if (money_ptr)
                        {
                            int step{ 10000 };
                            //ImGui::PushID("MyPush");
                            ImGui::SetNextItemWidth(400.0f * scale);
                            if (ImGui::InputInt("##Money", (int*)money_ptr, step, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
                            {
                                PlaySoundA(MAKEINTRESOURCEA(102), HModule, SND_RESOURCE | SND_ASYNC);
                            }
                            //ImGui::PopID();
                            ImGui::SameLine();
                            HelpMarker("Check the box to freeze value. Exit Pause Menu and re-open it for it to refresh. Don't recommend going higher than 10,000,000");

                        }

                        uintptr_t SilverPts_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x28, 0x8D8 });

                        align_text("Alt+Numpad 1");
                        if (ImGui::Checkbox("Silver Points", &toggle8))
                        {
                            if (SilverPts_ptr)
                                silver_points_value = *(int*)SilverPts_ptr;

                            PlayToggleSound(toggle8);
                        }
                        ImGui::SameLine();

                        if (SilverPts_ptr)
                        {
                            int step{ 5 };
                            ImGui::SetNextItemWidth(400.0f * scale);
                            if (ImGui::InputInt("##SilverPts", (int*)SilverPts_ptr, step, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
                            {
                                int& val = *(int*)SilverPts_ptr;
                                val = std::clamp(val, 0, 200);

                                PlaySoundA(MAKEINTRESOURCEA(102), HModule, SND_RESOURCE | SND_ASYNC);
                            }
                            ImGui::SameLine();
                            HelpMarker("Check the box to freeze the value, I recommend unchecking it while not using it to avoid issues. 200 Silver Points is the max amount you can hold. Your Silver Points need to refresh after setting value here, just play the easiest mini-game you can find, win it once and that'll do it. The true value of Silver Points is only shown while you are at Leene Square. If you go to other places, say for example, inside Norstein Bekkler's Tent of Horrors, the Silver Points edit box will show a fake value, but it will show the true value again when you go back to Leene Square.");

                        }

                        align_text("Alt+Numpad 2");
                        if (ImGui::Checkbox("Game Speed", &toggle7))
                        {
                            PlayToggleSound(toggle7);
                        }

                        if (toggle7)
                        {
                            align_text(nullptr, TextAlignment::BeginChildren);
                            //ImGui::PushID("MyPush2");
                            ImGui::SetNextItemWidth(400.0f * scale);

                            ImGui::SliderFloat("##GameSpeed", &gamespeed_value, 0.2f, 4.0f);

                            //ImGui::PopID();
                            ImGui::SameLine();
                            HelpMarker("Default Game Speed value is 1.0. Ctrl+Left Click on slider to input value. Beware that inputting a value this way can go out of bounds");
                            align_text(nullptr, TextAlignment::EndChildren);
                        }

                        ImGui::NewLine();

                        align_text(nullptr, TextAlignment::EndTab);
                        ImGui::EndTabItem();
                    }

                    if (ImGui::BeginTabItem("Misc"))
                    {
                        align_text(nullptr, TextAlignment::BeginTab);
                        align_text("Alt+Home");
                        if (ImGui::Button("Deactivate all cheats"))
                        {
                            DeactivateAllCheats();
                            PlayToggleSound(false);
                        }
                        align_text("Ctrl+Alt+Home");
                        if (ImGui::Checkbox("Disable all hotkeys", &disableAllHotkeys))
                            PlayToggleSound(disableAllHotkeys);
                        ImGui::NewLine();
                        fontManager.FontCombo(HModule);
                        fontManager.ColorControls(HModule);
                        align_text(nullptr, TextAlignment::EndTab);
                        ImGui::EndTabItem();
                    }

                    ImGui::EndTabBar();
                }
                ImGui::PopStyleColor();
            }
            ImGui::End();
            ImGui::PopStyleColor(appearanceStyleColorCount);
        }
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        TrainerLog::Submitted(IsMenuOpen,
            static_cast<int>(ImGui::GetDrawData()->DisplaySize.x), static_cast<int>(ImGui::GetDrawData()->DisplaySize.y),
            ImGui::GetDrawData()->TotalVtxCount, ImGui::GetDrawData()->TotalIdxCount);

        if (Detach_ImGui)
            Shutdown();

        return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));
    }
    return TRAINER_LOG_WIN32("Original SwapBuffers", oSwapBuffers(hDC));
}

DWORD WINAPI Setup(LPVOID)
{
    TrainerLog::WorkerSession logSession(HModule, "OpenGL");
    // An ASI loader can start this worker before libcocos2d is loaded.
    HMODULE cocosModule = nullptr;
    for (int attempt = 0; attempt < 300 && !cocosModule; ++attempt)
    {
        cocosModule = GetModuleHandleW(L"libcocos2d.dll");
        if (!cocosModule) Sleep(100);
    }
    if (!cocosModule)
    {
        TrainerLog::Write("Required libcocos2d module missing after startup wait.");
        return 1;
    }
    libcocos_base = reinterpret_cast<DWORD>(cocosModule);
    TrainerLog::Write("Required libcocos2d module available.");

    swapBuffersTarget = reinterpret_cast<LPVOID>(GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "SwapBuffers"));
    TrainerLog::Write("GDI32 SwapBuffers export=%s", swapBuffersTarget ? "available" : "missing");
    if (!swapBuffersTarget || TRAINER_LOG_STATUS("MH_Initialize", MH_Initialize()) != MH_OK)
        return 1;
    if (TRAINER_LOG_STATUS("MH_CreateHook", MH_CreateHook(swapBuffersTarget, TrainerRenderGate::Create(swapBuffersTarget, reinterpret_cast<void*>(hSwapBuffers), 1),
        reinterpret_cast<LPVOID*>(&oSwapBuffers))) != MH_OK)
    {
        TrainerInputCapture::Shutdown();
        TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
        return 1;
    }
    // Godmode & One Hit Kill hook
    DWORD module_address0 = moduleBase + 0x90F85;
    JumpBack0 = module_address0 + 6; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode0", Hook((void*)module_address0, (void*)TestHookCode0, 6));

    // Infinite Items (Outside of Battle) hook
    DWORD module_address2_0 = moduleBase + 0xB6565;
    JumpBack2_0 = module_address2_0 + 5; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode2_0", Hook((void*)module_address2_0, (void*)TestHookCode2_0, 5));

    // Infinite Items (Battle) hook
    DWORD module_address2_1 = moduleBase + 0x4ACE3;
    JumpBack2_1 = module_address2_1 + 7; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode2_1", Hook((void*)module_address2_1, (void*)TestHookCode2_1, 7));

    // Fast Level-Ups hook
    DWORD module_address3 = moduleBase + 0x94E23;
    JumpBack3 = module_address3 + 10; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode3", Hook((void*)module_address3, (void*)TestHookCode3, 10));

    // Fast TP (Tech Points) hook
    DWORD module_address4 = moduleBase + 0xAC2A0;
    JumpBack4 = module_address4 + 7; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode4", Hook((void*)module_address4, (void*)TestHookCode4, 7));

    // Walk Through Walls (Inside 1) hook
    DWORD module_address5 = moduleBase + 0x1737D7;
    JumpBack5_0 = module_address5 + 6; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode5_0", Hook((void*)module_address5, (void*)TestHookCode5_0, 6));
    // Walk Through Walls (Inside 2) hook
    DWORD module_address6 = moduleBase + 0x178DC7;
    JumpBack5_1 = module_address6 + 6; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode5_1", Hook((void*)module_address6, (void*)TestHookCode5_1, 6));

    // Walk Through Walls (Outside) hook
    DWORD module_address7 = moduleBase + 0x266391;
    JumpBack6 = module_address7 + 6; // Address + length
    TRAINER_LOG_BOOL("Hook TestHookCode6", Hook((void*)module_address7, (void*)TestHookCode6, 6));

    // Resolve input libraries/devices on the setup worker, never the first render frame.
    TrainerInputCapture::EnsureInstalled(true);

    // Start rendering after the existing game patch setup is complete.
    if (TRAINER_LOG_STATUS("MH_EnableHook", MH_EnableHook(swapBuffersTarget)) != MH_OK)
    {
        TrainerInputCapture::Shutdown();
        TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
        return 1;
    }

    TrainerLog::Ready();

    while (true)
    {
        TrainerLog::Heartbeat();
        if (GetAsyncKeyState(VK_MENU) & 0x8000 && GetAsyncKeyState(VK_END) & 0x8000)
        {
            Detach_ImGui = true;
            break;
        }
        Sleep(10);
    }
    return 0;
}

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        HModule = hModule;
        HANDLE setupThread = CreateThread(nullptr, 0, Setup, nullptr, 0, nullptr);
        if (setupThread) CloseHandle(setupThread);
    }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT __stdcall WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (!TrainerMenuInput::Ready()) return oWndProc ? CallWindowProc(oWndProc, hWnd, msg, wParam, lParam) : DefWindowProc(hWnd, msg, wParam, lParam);
    if (msg == WM_KEYDOWN)
    {
        /*if (wParam == VK_INSERT)
        {
            IsMenuOpen = !IsMenuOpen;
        }*/
    }

    ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
    LRESULT captureResult = 0;
    if (TrainerInputCapture::FilterWindowMessage(IsMenuOpen, hWnd, msg, wParam, lParam, captureResult))
        return captureResult;

    if (IsMenuOpen)
    {
        switch (msg)
        {

        case WM_KEYDOWN:
        {
            return 0;
        }

        case WM_LBUTTONDOWN:
        {
            return 0;
        }

        case WM_RBUTTONDOWN:
        {
            return 0;
        }

        case WM_MOUSEWHEEL:
        {
            return 0;
        }

        case WM_MOUSEMOVE:
        {
            return 0;
        }

        case WM_INPUT:
        {
            return 0;
        }

        }
    }

    const auto result = CallWindowProc(oWndProc, hWnd, msg, wParam, lParam);
    return result;
}
