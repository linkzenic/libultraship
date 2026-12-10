#pragma once

#include <imgui_internal.h>

namespace Ship {
// Evaluate after drawing the UI: Active reflects this frame, so closed windows
// do not keep gameplay controls hidden. Locked/pass-through HUDs never capture.
inline bool HasInteractiveMobileWindow(const ImGuiContext& context, ImGuiID gameWindow, ImGuiID deckWindow) {
    for (const ImGuiWindow* window : context.Windows) {
        if (!window->Active || window->IsFallbackWindow || window->Hidden || window->ID == gameWindow ||
            window->ID == deckWindow) {
            continue;
        }
        if (window->Flags & (ImGuiWindowFlags_NoMouseInputs | ImGuiWindowFlags_ChildWindow |
                             ImGuiWindowFlags_Tooltip | ImGuiWindowFlags_DockNodeHost)) {
            continue;
        }
        return true;
    }
    return false;
}
} // namespace Ship
