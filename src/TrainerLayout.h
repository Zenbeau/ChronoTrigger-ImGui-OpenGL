#pragma once
#include "../ext/imgui/imgui.h"
#include <cmath>
#include <algorithm>

enum class TextAlignment { BeginTab, Hotkey, BeginChildren, EndChildren, EndTab };

// One helper aligns every row and tab to the widest shortcut in the entire menu.
inline void align_text(const char* text = nullptr,
    TextAlignment operation = TextAlignment::Hotkey)
{
    static float hotkeyStartX = 0.0f;
    static float controlOffset = 0.0f;
    static float childOffset = 0.0f;
    static float childIndent = 0.0f;
    if (operation == TextAlignment::BeginTab)
    {
        hotkeyStartX = ImGui::GetCursorPosX();
        childOffset = 0.0f;
        // 2.1 four-space tab stops: 30% less than the previous three-tab indent.
        constexpr float childIndentTabs = 2.1f;
        childIndent = std::ceil(ImGui::CalcTextSize("    ").x * childIndentTabs);
        const char* menuHotkeys[] = {
            "Numpad 0", "Numpad 1", "Numpad 2", "Numpad 3", "Numpad 4",
            "Numpad 5", "Numpad 6", "Numpad 7", "Numpad 8", "Numpad 9",
            "Alt+Numpad 0", "Alt+Numpad 1", "Alt+Numpad 2", "Alt+Home", "Ctrl+Alt+Home"
        };
        float width = 0.0f;
        for (const char* hotkey : menuHotkeys)
            width = (std::max)(width, ImGui::CalcTextSize(hotkey).x);
        const float gap = (std::max)(ImGui::GetStyle().ItemSpacing.x * 2.0f, ImGui::GetFontSize() * 0.65f);
        controlOffset = width > 0.0f ? std::ceil(width + gap) : 0.0f;
        // Native trees and explicit checkbox expansions use the same indentation.
        ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, childIndent);
        if (controlOffset > 0.0f)
            ImGui::Indent(controlOffset);
        return;
    }
    if (operation == TextAlignment::BeginChildren)
    {
        childOffset += childIndent;
        ImGui::Indent(childIndent);
        return;
    }
    if (operation == TextAlignment::EndChildren)
    {
        ImGui::Unindent(childIndent);
        childOffset -= childIndent;
        return;
    }
    if (operation == TextAlignment::EndTab)
    {
        if (controlOffset > 0.0f)
            ImGui::Unindent(controlOffset);
        ImGui::PopStyleVar();
        return;
    }
    if (text && text[0])
    {
        const float controlStartX = ImGui::GetCursorPosX();
        ImGui::SetCursorPosX(hotkeyStartX);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(text);
        ImGui::SameLine(controlStartX);
    }
}


namespace TrainerLayout {
    inline ImGuiStorage& ComboScroll() { static ImGuiStorage scroll; return scroll; }
    inline bool RememberedCombo(const char* label, int* selection, const char* const items[], int count) {
        const ImGuiID id = ImGui::GetID(label);
        const char* preview = *selection >= 0 && *selection < count ? items[*selection] : "";
        if (!ImGui::BeginCombo(label, preview)) return false;
        const bool appearing = ImGui::IsWindowAppearing();
        if (appearing) ImGui::SetScrollY(ComboScroll().GetFloat(id, 0.0f));
        bool changed = false;
        for (int i = 0; i < count; ++i) {
            ImGui::PushID(i);
            if (ImGui::Selectable(items[i], i == *selection)) { *selection = i; changed = true; }
            ImGui::PopID();
        }
        if (!appearing) ComboScroll().SetFloat(id, ImGui::GetScrollY());
        ImGui::EndCombo();
        return changed;
    }
}
