#include "PlaybackEditorWindow.h"
#include "Overlay/imgui_utils.h"
#include <vector>

void PlaybackEditorWindow::BeforeDraw()
{
	ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 36, ImGui::GetFontSize() * 36), ImGuiCond_FirstUseEver);
}

void PlaybackEditorWindow::Draw() {
    static std::vector<std::vector<char>> playback_slot_buffers = { PlaybackSlot(1).get_slot_buffer(),
                                                                    PlaybackSlot(2).get_slot_buffer(),
                                                                    PlaybackSlot(3).get_slot_buffer(),
                                                                    PlaybackSlot(4).get_slot_buffer()
    };
    static std::vector<char> facing_direction_slot_buffers = { PlaybackSlot(1).get_facing_direction(),
                                                                    PlaybackSlot(2).get_facing_direction(),
                                                                    PlaybackSlot(3).get_facing_direction(),
                                                                    PlaybackSlot(4).get_facing_direction()
    };
    static int selected_slot = 0;
    static char facing_direction = 0;
    const char* slots[] = { "1", "2", "3", "4" };
    auto selected_slot_buffer = &playback_slot_buffers[selected_slot];
    ImGui::Combo("Slot##playback_editor_window", &selected_slot, slots, IM_ARRAYSIZE(slots));
    if(ImGui::Button("Refresh##playback_editor_window")) {
        playback_slot_buffers[selected_slot] = PlaybackSlot(selected_slot+1).get_slot_buffer();
        facing_direction_slot_buffers[selected_slot] = PlaybackSlot(selected_slot + 1).get_facing_direction();
    }
    ImGui::SameLine();
    ImGui::Text("Recording side: %s", facing_direction_slot_buffers[selected_slot] ? "right" : "left");
    ImGui::SameLine();
    if (ImGui::Button("Switch side")) {
        facing_direction_slot_buffers[selected_slot] = !facing_direction_slot_buffers[selected_slot];
    }
    ImGui::BeginChild("playback_editor_frames", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y)),true);
    ImGui::Columns(1);
    ImGui::Separator();
    ImGui::Columns(4, "mycolumns"); // 4-ways, with border
    ImGui::Separator();
    ImGui::Text("Edit"); ImGui::NextColumn();
    ImGui::Text("Frame"); ImGui::NextColumn();
    ImGui::Text("Input"); ImGui::NextColumn();
    ImGui::Text("Raw value"); ImGui::NextColumn();
    ImGui::Separator();
    int counter = 0;
    static float initialScrollPosition = 0.0f;
    static bool apply_scroll_pos = false;
    if (apply_scroll_pos) {
        ImGui::SetScrollY(initialScrollPosition); //if an element was removed or added, keep the same scroll position as last time
        apply_scroll_pos = false;
    }
    initialScrollPosition = ImGui::GetScrollY();
    for (std::vector<char>::iterator it = selected_slot_buffer->begin(); it != selected_slot_buffer->end(); it++)
    {
        
        ImGui::PushID((int)"playback_editor" + counter);
        //auto remove_row_button_pressed = ImGui::SmallButton("-");
        if (ImGui::SmallButton("-")) {
            //will remove current
            apply_scroll_pos = true;
            it = selected_slot_buffer->erase(it);
            ImGui::PopID();
            break;
        }
        ImGui::HoverTooltip("Remove this frame");
        ImGui::SameLine();
        if (ImGui::SmallButton("+B")) {
            //will copy current before
            apply_scroll_pos = true;
            it = selected_slot_buffer->insert(it, *it);
            ImGui::PopID();
            break;

        }
        ImGui::HoverTooltip("Insert a copy before this frame");
        ImGui::SameLine();
        if (ImGui::SmallButton("+A")) {
            //will copy current after
            apply_scroll_pos = true;
            it = selected_slot_buffer->insert(it + 1, *it);
            ImGui::PopID();
            break;
        }
        ImGui::HoverTooltip("Insert a copy after this frame");

        ImGui::NextColumn();
        ImGui::Text("%d", counter+1); ImGui::NextColumn();
        if (ImGui::SmallButton(PlaybackEditorWindow::interpret_move_absolute(*it).c_str())) {
            PlaybackEditorWindow::line_edit_ptr = &(*it);
            // start from the current input instead of the last edited one
            const int current_dir = (*it & 0x0f) - 1;
            edit_direction = current_dir >= 0 && current_dir < 9 ? current_dir : 4;
            for (int button = 0; button < 4; button++) {
                edit_buttons[button] = (*it & (0x10 << button)) != 0;
            }
            ImGui::OpenPopup("Edit Input");

        }; ImGui::NextColumn();
        ImGui::Text("0x%02x", (unsigned char)*it); ImGui::NextColumn();


        ImGui::Separator();

        //ImGui::SetNextWindowPos(ImGui::GetMousePos(), ImGuiCond_FirstUseEver );
        if (ImGui::BeginPopupModal("Edit Input", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            if (PlaybackEditorWindow::line_edit_ptr != nullptr) {
                PlaybackEditorWindow::DrawEditLinePopup(PlaybackEditorWindow::line_edit_ptr);
                //PlaybackEditorWindow::DrawEditLinePopup();
            }
            ImGui::EndPopup();
        }
        
        ImGui::PopID();
        counter++;
        
        
    }
    ImGui::Columns(1);
    ImGui::Separator();

    ImGui::EndChild();
    if (ImGui::Button("Save to slot##playback_editor")) {
        PlaybackEditorWindow::playback_manager.load_into_slot(*selected_slot_buffer, facing_direction_slot_buffers[selected_slot], selected_slot + 1);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%d / %d frames", (int)selected_slot_buffer->size(), MAX_SLOT_FRAMES);
    return;
}
void PlaybackEditorWindow::DrawEditLinePopup(char* line) {
    // numpad notation, laid out like a numpad
    static const int numpad[9] = { 7, 8, 9, 4, 5, 6, 1, 2, 3 };
    static const char* const button_names[4] = { "A", "B", "C", "D" };
    const ImVec2 key_size(ImGui::GetFrameHeight() * 1.4f, ImGui::GetFrameHeight());

    ImGui::BeginGroup();
    ImGui::TextUnformatted("Direction");
    for (int i = 0; i < 9; i++) {
        if (i % 3 != 0) {
            ImGui::SameLine();
        }
        const std::string label = std::to_string(numpad[i]) + "##direction";
        if (ImGui::TabButton(label.c_str(), edit_direction == numpad[i] - 1, key_size)) {
            edit_direction = numpad[i] - 1;
        }
    }
    ImGui::EndGroup();

    ImGui::SameLine(0, ImGui::GetFontSize() * 1.5f);

    ImGui::BeginGroup();
    ImGui::TextUnformatted("Buttons");
    for (int i = 0; i < 4; i++) {
        if (i % 2 != 0) {
            ImGui::SameLine();
        }
        if (ImGui::TabButton(button_names[i], edit_buttons[i], key_size)) {
            edit_buttons[i] = !edit_buttons[i];
        }
    }
    ImGui::EndGroup();

    ImGui::Separator();

    const ImVec2 action_size(ImGui::GetFontSize() * 6, 0);
    if (ImGui::Button("OK", action_size)) {
        int input = edit_direction + 1;
        for (int i = 0; i < 4; i++) {
            if (edit_buttons[i]) {
                input |= 0x10 << i;
            }
        }
        *line = (char)input;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", action_size)) {
        ImGui::CloseCurrentPopup();
    }
}
std::string PlaybackEditorWindow::interpret_move_absolute(char move) {
    auto button_bits = move & 0xf0;
    auto direction_bits = move & 0x0f;
    std::string move_t{ "" };
    bool abs = true;
    switch (direction_bits) {
    case 0x5:
        move_t += "Neutral";
        break;
    case 0x4:
        move_t += "Left";
        break;
    case 0x1:
        move_t += "DownLeft";
        break;
    case 0x2:
        move_t += "Down";
        break;
    case 0x3:
        move_t += "DownRight";
        break;
    case 0x6:
        move_t += "Right";
        break;
    case 0x9:
        move_t += "UpRight";
        break;
    case 0x8:
        move_t += "Up";
        break;
    case 0x7:
        move_t += "UpLeft";
        break;
    }
    switch (button_bits) {
    case 0x10:
        move_t += "+A";
        break;
    case 0x20:
        move_t += "+B";
        break;
    case 0x40:
        move_t += "+C";
        break;
    case 0x80:
        move_t += "+D";
        break;
    case 0x30:
        move_t += "+A+B";
        break;
    case 0x50:
        move_t += "+A+C";
        break;
    case 0x90:
        move_t += "+A+D";
        break;
    case 0x60:
        move_t += "+B+C";
        break;
    case 0xA0:
        move_t += "+B+D";
        break;
    case 0xC0:
        move_t += "+C+D";
        break;
    case 0xB0:
        move_t += "+A+B+D";
        break;
    case 0x70:
        move_t += "+A+B+C";
        break;
    case 0xD0:
        move_t += "+A+C+D";
        break;
    case 0xE0:
        move_t += "+B+C+D";
        break;
    case 0xF0:
        move_t += "+A+B+C+D";
        break;
    }

    return move_t;
}

std::string PlaybackEditorWindow::interpret_move_L_R(char move, int side) {
    auto button_bits = move & 0xf0;
    auto direction_bits = move & 0x0f;
    std::string move_t{ "" };
    bool abs = true;
    switch (direction_bits) {
    case 0x5:
        move_t += "Neutral";
        break;
    case 0x4:
        move_t += "Left";
        break;
    case 0x1:
        move_t += "DownLeft";
        break;
    case 0x2:
        move_t += "Down";
        break;
    case 0x3:
        move_t += "DownRight";
        break;
    case 0x6:
        move_t += "Right";
        break;
    case 0x9:
        move_t += "UpRight";
        break;
    case 0x8:
        move_t += "Up";
        break;
    case 0x7:
        move_t += "UpLeft";
        break;
    }
    switch (button_bits) {
    case 0x10:
        move_t += "+A";
        break;
    case 0x20:
        move_t += "+B";
        break;
    case 0x40:
        move_t += "+C";
        break;
    case 0x80:
        move_t += "+D";
        break;
    case 0x30:
        move_t += "+A+B";
        break;
    case 0x50:
        move_t += "+A+C";
        break;
    case 0x90:
        move_t += "+A+D";
        break;
    case 0x60:
        move_t += "+B+C";
        break;
    case 0xA0:
        move_t += "+B+D";
        break;
    case 0xC0:
        move_t += "+C+D";
        break;
    case 0xB0:
        move_t += "+A+B+D";
        break;
    case 0x70:
        move_t += "+A+B+C";
        break;
    case 0xD0:
        move_t += "+A+C+D";
        break;
    case 0xE0:
        move_t += "+B+C+D";
        break;
    case 0xF0:
        move_t += "+A+B+C+D";
        break;
    }

    return move_t;
}