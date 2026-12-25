#include "ReplayDBPopupWindow.h"

#include "Core/interfaces.h"
#include "Core/Settings.h"
#include "Overlay/imgui_utils.h"

#include <string>

void ReplayDBPopupWindow::BeforeDraw()
{
	ImGui::SetNextWindowPosCenter(ImGuiCond_Always);
}

void ReplayDBPopupWindow::Draw()
{
	ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30);
	ImGui::TextUnformatted("The mod can upload your replays to a public database after each online match.");
	ImGui::Spacing();
	ImGui::BulletText("Everyone can find, watch and download uploaded replays");
	ImGui::BulletText("Matches can be searched by character");
	ImGui::BulletText("Your replays stay available after the 100 replay limit of the game");
	ImGui::Spacing();
	ImGui::TextUnformatted("If you turn it off, your matches are not uploaded, even if your opponent has it turned on.");
	ImGui::Spacing();
	ImGui::TextDisabled("Server: %s", g_modVals.uploadReplayDataHost.c_str());
	ImGui::TextDisabled("You can change this later on the Online tab of the main window or in settings.ini.");
	ImGui::PopTextWrapPos();

	ImGui::Separator();

	const char* const currentChoice = g_modVals.uploadReplayData == 1
		? "on"
		: g_modVals.uploadReplayData == 0 ? "off" : "not chosen yet, nothing is uploaded";
	ImGui::Text("Current setting: %s", currentChoice);

	const ImVec2 buttonSize(ImGui::GetFontSize() * 9, 0);

	if (ImGui::Button("Turn uploads on", buttonSize))
	{
		SetUpload(1);
	}

	ImGui::SameLine();

	if (ImGui::Button("Turn uploads off", buttonSize))
	{
		SetUpload(0);
	}
}

void ReplayDBPopupWindow::SetUpload(int value)
{
	Settings::changeSetting("UploadReplayData", std::to_string(value));
	Settings::loadSettingsFile();
	g_modVals.uploadReplayData = value;
	Close();
}
