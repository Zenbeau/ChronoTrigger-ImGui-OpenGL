// Main.cpp : Defines the entry point for the DLL application.
#include "../ext/pch.h"
#include "../ext/imgui/imgui.h"
#include "../ext/libmem.hpp"
#include "../ext/imgui/imgui_impl_opengl3.h"
#include "../ext/imgui/imgui_impl_win32.h"
#include "../ext/assets/Font.h"
#include <mmsystem.h>  // for playing sounds
#pragma comment(lib, "Winmm.lib")  // for playing sounds
#include <fstream>   // for std::ifstream
#include <string>    // for std::string, std::getline
#include <algorithm> // for std::clamp

HDC g_HDC;
HWND g_hwnd = NULL;
DWORD moduleBase = (DWORD)GetModuleHandle(NULL);
DWORD libcocos_base = (DWORD)GetModuleHandle(L"libcocos2d.dll");  // Game Speed
HMODULE HModule = NULL;

bool Init_ImGUI = false;
bool Detach_ImGui = false;
bool IsMenuOpen = true;
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
WNDPROC oWndProc = 0;
typedef void(__stdcall* SwapBuffers_t) (HDC hDC);
SwapBuffers_t oSwapBuffers;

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

bool Hook(void* hookAddress, void* functiona, int len)
{
    if (len < 5)
    {
        return false;
    }

    DWORD protection;
    VirtualProtect(hookAddress, len, PAGE_EXECUTE_READWRITE, &protection);

    memset(hookAddress, 0x90, len);

    DWORD relativeAddress = ((DWORD)functiona - (DWORD)hookAddress) - 5;

    *(BYTE*)hookAddress = 0xE9; //Is jmp instruction in assembly
    *(DWORD*)((DWORD)hookAddress + 1) = relativeAddress;

    DWORD temp;
    VirtualProtect(hookAddress, len, protection, &temp);

    return true;
}

void setmemory_safe(void* AddressHere, void* value, int Length)
{
    DWORD Protector;
    VirtualProtect((LPVOID)AddressHere, Length, PAGE_EXECUTE_READWRITE, &Protector);

    memcpy(AddressHere, value, Length);
    DWORD Temporary;

    VirtualProtect((LPVOID)AddressHere, Length, Protector, &Temporary);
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

    VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, PAGE_READWRITE, &old_protect);
    *(float*)(libcocos_base + 0x49C368) = 1000000.0f * (1.0f / gamespeed_value);
    VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, old_protect, &temp_protect);
}

void Default_GameSpeed()
{
    DWORD old_protect = 0;
    DWORD temp_protect = 0;
    VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, PAGE_READWRITE, &old_protect);
    *(float*)(libcocos_base + 0x49C368) = 1000000.0f;  // Default Game Speed value
    VirtualProtect((LPVOID)((libcocos_base + 0x49C368)), 4, old_protect, &temp_protect);
}

void ExitDLL()
{
    Sleep(1000);
    FreeLibraryAndExitThread(HModule, 0);
}

void Shutdown()
{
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

    SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)oWndProc);
    mem::in::detour_restore((mem::voidptr_t)GetProcAddress(GetModuleHandle(L"GDI32.dll"),
        "SwapBuffers"), (mem::byte_t*)oSwapBuffers, 7);
    CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ExitDLL, NULL, 0, NULL);
}

// to align ImGui text
void align_text(const char* text, float width_avail, float padding = 0)
{
    ImVec2 size = ImGui::CalcTextSize(text);
    ImGui::SameLine(((width_avail / 1.1f) - (size.x / 1.1f)) + padding);
    ImGui::Text(text);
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

class FontManager {
public:
    FontManager() noexcept;
    void LoadFont(ImGuiIO& io) noexcept;
    void UpdateFont(ImGuiIO& io) noexcept;
    void FontCombo() noexcept;
    float GetCurrentFontSize() const noexcept;

private:
    int selected_index{};
    bool font_needs_update{ false };

    float GetFontSizeFromIndex(int index) const noexcept;
    void SaveFontSetting(int index) const;  // save font index to .txt file
    int LoadFontSetting() const;  // load from .txt file containing font index
};

static FontManager fontManager;

FontManager::FontManager() noexcept {
    selected_index = LoadFontSetting();
}

float FontManager::GetFontSizeFromIndex(int index) const noexcept {
    switch (index)
    {
    case 0: return 15.0f;
    case 1: return 25.0f;
    case 2: return 35.0f;
    case 3: return 45.0f;
    case 4: return 55.0f;
    default: return 35.0f;
    }
}

float FontManager::GetCurrentFontSize() const noexcept {
    return GetFontSizeFromIndex(selected_index);
}

void FontManager::SaveFontSetting(int index) const {
    std::ofstream file("imgui_config.txt");
    file << "FontIndex=" << index << "\n";
}

int FontManager::LoadFontSetting() const {
    std::ifstream file("imgui_config.txt");
    std::string line;
    int index = 2;

    while (std::getline(file, line)) {
        if (line.find("FontIndex=") != std::string::npos) {
            index = std::stoi(line.substr(line.find('=') + 1));
            return std::clamp(index, 0, 4);
        }
    }
    return 2;
}

void FontManager::LoadFont(ImGuiIO& io) noexcept {
    float initial_font_size = GetFontSizeFromIndex(selected_index);

    ImFontConfig font_cfg;
    font_cfg.FontDataOwnedByAtlas = false;

    if (!io.Fonts->AddFontFromMemoryTTF(
        nameFont,
        nameFontSize,
        initial_font_size,
        &font_cfg)) {
        io.Fonts->AddFontDefault();  // fallback to default font if chosen memory font fails
    }
}

void FontManager::UpdateFont(ImGuiIO& io) noexcept {
    if (!font_needs_update) return;

    ImGui_ImplOpenGL3_DestroyFontsTexture();
    io.Fonts->Clear();

    float size = GetFontSizeFromIndex(selected_index);

    ImFontConfig font_cfg;
    font_cfg.FontDataOwnedByAtlas = false;

    if (!io.Fonts->AddFontFromMemoryTTF(
        nameFont,
        nameFontSize,
        size,
        &font_cfg)) {
        io.Fonts->AddFontDefault();  // fallback
    }

    ImGui_ImplOpenGL3_CreateFontsTexture();
    font_needs_update = false;
}

void FontManager::FontCombo() noexcept {
    static const char* items[] = { "x1", "x2", "x3", "x4", "x5" };

    float current_font_size = GetFontSizeFromIndex(selected_index);
    float scale = current_font_size / 35.0f;

    ImGui::SetNextItemWidth(200.0f * scale);

    if (ImGui::Combo("Select a font size", &selected_index, items, IM_ARRAYSIZE(items))) {
        SaveFontSetting(selected_index);
        font_needs_update = true;

        PlaySoundA(MAKEINTRESOURCEA(102), HModule, SND_RESOURCE | SND_ASYNC);
    }
}

void __stdcall hSwapBuffers(HDC hDC)
{
    g_HDC = hDC;

    if (!Init_ImGUI)
    {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        fontManager.LoadFont(io);
        
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

        ImGui::StyleColorsDark();

        ImGui_ImplWin32_InitForOpenGL(g_hwnd);
        ImGui_ImplOpenGL3_Init();

        Init_ImGUI = true;
    }

    if (GetAsyncKeyState(VK_INSERT) & 1)
    {
        IsMenuOpen = !IsMenuOpen;
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD0) & 1)
        {
            godmode_flag = !godmode_flag;  // Godmode hotkey

            PlayToggleSound(godmode_flag);
        }
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD1) & 1)
        {
            ohk_flag = !ohk_flag;  // One Hit Kill hotkey
            
            PlayToggleSound(ohk_flag);
        }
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

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD2) & 1)
        {
            mp_flag = !mp_flag;  // Infinite MP hotkey

            PlayToggleSound(mp_flag);
        }
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD3) & 1)
        {
            items_flag = !items_flag;  // Infinite Items (inside and outside of battle) hotkey

            PlayToggleSound(items_flag);
        }
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD4) & 1)
        {
            toggle3 = !toggle3;  // Fast Level Ups hotkey

            PlayToggleSound(toggle3);
        }
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD5) & 1)
        {
            toggle4 = !toggle4;  // Fast TP (Tech Points) hotkey

            PlayToggleSound(toggle4);
        }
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

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD6) & 1)
        {
            toggle1 = !toggle1;  // Player Can Always Attack hotkey

            PlayToggleSound(toggle1);
        }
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

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD7) & 1)
        {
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
        }
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD8) & 1)
        {
            toggle5 = !toggle5;  // Walk Through Walls (Inside) hotkey

            PlayToggleSound(toggle5);
        }
    }

    if (!GetAsyncKeyState(VK_MENU) & 1)
    {
        if (GetAsyncKeyState(VK_NUMPAD9) & 1)
        {
            toggle6 = !toggle6;  // Walk Through Walls (Outside) hotkey

            PlayToggleSound(toggle6);
        }
    }

    if (toggle9)
    {
        uintptr_t money_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x1A24 });
        *(int*)money_ptr = money_value;
    }

    if (GetAsyncKeyState(VK_MENU) && (GetAsyncKeyState(VK_NUMPAD0) & 1))
    {
        uintptr_t money_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x1A24 });
        if (money_ptr)  // check if null ptr
        {
            money_value = *(int*)money_ptr;
        }

        toggle9 = !toggle9;  // Infinite Money hotkey

        PlayToggleSound(toggle9);
    }

    if (toggle8)
    {
        uintptr_t SilverPts_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x28, 0x8D8 });
        *(int*)SilverPts_ptr = silver_points_value;
    }

    if (GetAsyncKeyState(VK_MENU) && (GetAsyncKeyState(VK_NUMPAD1) & 1))
    {
        uintptr_t SilverPts_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x28, 0x8D8 });
        if (SilverPts_ptr)  // check if null ptr
        {
            silver_points_value = *(int*)SilverPts_ptr;
        }

        toggle8 = !toggle8;  // Infinite Silver Points hotkey

        PlayToggleSound(toggle8);
    }

    if (GetAsyncKeyState(VK_MENU) && (GetAsyncKeyState(VK_NUMPAD2) & 1))
    {
		toggle7 = !toggle7;  // Game Speed hotkey
        
        PlayToggleSound(toggle7);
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
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        //ImGui::GetIO().MouseDrawCursor = IsMenuOpen;
        //ImGui::GetIO().WantCaptureMouse = true; 
        
        if (IsMenuOpen)
        {
            ImGui::SetNextWindowSize(ImVec2(1000, 1000), ImGuiCond_FirstUseEver);

            ImGui::PushStyleColor(ImGuiCol_Text, ImColor(222, 0, 0).Value);  // push red
            ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImColor(255, 255, 255, 180).Value);  // push transparent grey
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImColor(0, 0, 0, 210).Value);  // push transparent black
            ImGui::PushStyleColor(ImGuiCol_ResizeGrip, ImColor(133, 0, 0, 180).Value);  // push red
            ImGui::PushStyleColor(ImGuiCol_ResizeGripActive, ImColor(60, 60, 60, 180).Value);  // push darker grey)
            ImGui::PushStyleColor(ImGuiCol_ResizeGripHovered, ImColor(90, 90, 90, 180).Value);  // push lighter grey)
            ImGuiStyle* style = &ImGui::GetStyle();
            style->WindowTitleAlign = ImVec2(0.5, 0.5);
            
            if (ImGui::Begin("Chrono Trigger (ImGui Trainer)", NULL, ImGuiWindowFlags_NoCollapse))
            {
                ImGui::PopStyleColor(6);
                ImGui::PushStyleColor(ImGuiCol_Text, ImColor(255, 255, 255).Value);  // push white
                ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ImColor(133, 0, 0).Value);  // push red
                ImGui::PushStyleColor(ImGuiCol_CheckMark, ImColor(222, 0, 0).Value);  // push red
                ImGui::PushStyleColor(ImGuiCol_FrameBg, ImColor(80, 80, 80, 170).Value);  // push darker grey
                ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImColor(40, 40, 40).Value);  // push darker grey
                ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImColor(100, 100, 100).Value);  // push light grey
                ImGui::PushStyleColor(ImGuiCol_NavWindowingDimBg, ImColor(255, 255, 255, 170).Value);  // push white grey
                ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImColor(133, 0, 0, 220).Value);  // push darker red
                ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImColor(133, 0, 0, 255).Value);  // push red
                ImGui::PushStyleColor(ImGuiCol_Tab, ImColor(70, 70, 70, 200).Value);  // push grey
                ImGui::PushStyleColor(ImGuiCol_TabActive, ImColor(200, 0, 0, 180).Value);  // push red
                ImGui::PushStyleColor(ImGuiCol_TabHovered, ImColor(133, 0, 0, 130).Value);  // push dark red
                ImGui::PushStyleColor(ImGuiCol_Button, ImColor(60, 60, 60, 200).Value);  // push dark grey
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImColor(200, 0, 0, 180).Value);  // push brighter red
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImColor(90, 90, 90).Value);  // push lighter grey
                ImGui::PushStyleColor(ImGuiCol_Header, ImColor(46, 46, 46, 200).Value);  // push grey
                ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImColor(200, 0, 0, 180).Value);  // push red
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImColor(133, 0, 0, 130).Value);  // push dark red

                float defaultHeight = ImGui::GetFrameHeight();
                float scale = fontManager.GetCurrentFontSize() / 35.0f;

                if (ImGui::BeginTabBar("MyTabBar"))
                {
                    if (ImGui::BeginTabItem("Cheats"))
                    {
                        //ImGui::ToggleButton("Button", &cheat_Flag);
                        
                        if (ImGui::Checkbox("Godmode", &godmode_flag))
                        {
                            PlayToggleSound(godmode_flag);
                        }
                        align_text("Numpad 0", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("One Hit Kill", &ohk_flag))
                        {
                            PlayToggleSound(ohk_flag);
                        }
                        align_text("Numpad 1", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Infinite MP", &mp_flag))
                        {
                            PlayToggleSound(mp_flag);
                        }
                        align_text("Numpad 2", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Infinite Items", &items_flag))
                        {
                            PlayToggleSound(items_flag);
                        }
                        ImGui::SameLine();
                        HelpMarker("If using outside of battle, exit Inventory Menu and re-open it to refresh");
                        align_text("Numpad 3", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Fast Level Ups", &toggle3))
                        {
                            PlayToggleSound(toggle3);
                        }
                        align_text("Numpad 4", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Fast TP (Tech Points)", &toggle4))
                        {
                            PlayToggleSound(toggle4);
                        }
                        ImGui::SameLine();
                        HelpMarker("Activate then win a maximum of 2 battles for it to take effect");
                        align_text("Numpad 5", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Player Can Always Attack", &toggle1))
                        {
                            PlayToggleSound(toggle1);
                        }
                        align_text("Numpad 6", ImGui::GetContentRegionAvail().x);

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
                        align_text("Numpad 7", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Walk Through Walls (Inside)", &toggle5))
                        {
                            PlayToggleSound(toggle5);
                        }
                        align_text("Numpad 8", ImGui::GetContentRegionAvail().x);

                        if (ImGui::Checkbox("Walk Through Walls (Outside)", &toggle6))
                        {
                            PlayToggleSound(toggle6);
                        }
                        align_text("Numpad 9", ImGui::GetContentRegionAvail().x);

                        DWORD money_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x1A24 });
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
                            align_text("Alt + Numpad 0", ImGui::GetContentRegionAvail().x);
                        }

                        uintptr_t SilverPts_ptr = mem::FindAddress(moduleBase + 0x41B4C4, { 0x28, 0x8D8 });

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
                            align_text("Alt + Numpad 1", ImGui::GetContentRegionAvail().x);
                        }
                        
                        if (ImGui::Checkbox("Game Speed", &toggle7))
                        {
                            PlayToggleSound(toggle7);
                        }
                        align_text("Alt + Numpad 2", ImGui::GetContentRegionAvail().x);
                                            
                        if (toggle7)
                        {
                            //ImGui::PushID("MyPush2");
                            ImGui::SetNextItemWidth(400.0f * scale);

                            ImGui::SliderFloat("##GameSpeed", &gamespeed_value, 0.2f, 4.0f);

                            //ImGui::PopID();
                            ImGui::SameLine();
                            HelpMarker("Default Game Speed value is 1.0. Ctrl+Left Click on slider to input value. Beware that inputting a value this way can go out of bounds");
                        }
                        
                        ImGui::NewLine();
                        fontManager.FontCombo();

                        ImGui::EndTabItem();
                    }
                    
                    ImGui::EndTabBar();
                }
                ImGui::PopStyleColor(18);
                ImGui::End();
            }
        }
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (Detach_ImGui)
            Shutdown();

        oSwapBuffers(hDC);
        return;
    }
}

void Setup()
{
    // Godmode & One Hit Kill hook
    DWORD module_address0 = moduleBase + 0x90F85;
    JumpBack0 = module_address0 + 6; // Address + length
    Hook((void*)module_address0, (void*)TestHookCode0, 6);
    
    // Infinite Items (Outside of Battle) hook
    DWORD module_address2_0 = moduleBase + 0xB6565;
    JumpBack2_0 = module_address2_0 + 5; // Address + length
    Hook((void*)module_address2_0, (void*)TestHookCode2_0, 5);
    
    // Infinite Items (Battle) hook
    DWORD module_address2_1 = moduleBase + 0x4ACE3;
    JumpBack2_1 = module_address2_1 + 7; // Address + length
    Hook((void*)module_address2_1, (void*)TestHookCode2_1, 7);
    
    // Fast Level-Ups hook
    DWORD module_address3 = moduleBase + 0x94E23;
    JumpBack3 = module_address3 + 10; // Address + length
    Hook((void*)module_address3, (void*)TestHookCode3, 10);
    
    // Fast TP (Tech Points) hook
    DWORD module_address4 = moduleBase + 0xAC2A0;
    JumpBack4 = module_address4 + 7; // Address + length
    Hook((void*)module_address4, (void*)TestHookCode4, 7);
    
    // Walk Through Walls (Inside 1) hook
    DWORD module_address5 = moduleBase + 0x1737D7;
    JumpBack5_0 = module_address5 + 6; // Address + length
    Hook((void*)module_address5, (void*)TestHookCode5_0, 6);
    // Walk Through Walls (Inside 2) hook
    DWORD module_address6 = moduleBase + 0x178DC7;
    JumpBack5_1 = module_address6 + 6; // Address + length
    Hook((void*)module_address6, (void*)TestHookCode5_1, 6);

    // Walk Through Walls (Outside) hook
    DWORD module_address7 = moduleBase + 0x266391;
    JumpBack6 = module_address7 + 6; // Address + length
    Hook((void*)module_address7, (void*)TestHookCode6, 6);

    g_hwnd = *(HWND*)((uintptr_t)GetModuleHandle(L"libcocos2d.dll") + 0x883240);
    g_hwnd = *(HWND*)((uintptr_t)g_hwnd + 0x288);

    uintptr_t addr = (uintptr_t)GetProcAddress(GetModuleHandle(L"GDI32.dll"), "SwapBuffers");
    if (addr)
    {
        oWndProc = (WNDPROC)SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);

        oSwapBuffers = (SwapBuffers_t)mem::in::detour_trampoline((mem::voidptr_t)addr, (mem::voidptr_t)hSwapBuffers, 7);
    }
    else
    {
        MessageBox(g_hwnd, L"Failed to initialize Cheat Menu. Could not get function \"SwapBuffers\" from module \"GDI32.dll\".", L"Error", MB_ICONERROR | MB_OK);
    }

    while (true)
    {
        if (GetAsyncKeyState(VK_MENU) & 0x8000 && GetAsyncKeyState(VK_END) & 0x8000)
        {
            Detach_ImGui = true;
            break;
        }
    }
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
        CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)(Setup), NULL, 0, 0);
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
    if (msg == WM_KEYDOWN)
    {
        /*if (wParam == VK_INSERT)
        {
            IsMenuOpen = !IsMenuOpen;
        }*/
    }

    ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);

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
