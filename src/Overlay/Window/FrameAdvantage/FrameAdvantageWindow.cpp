#pragma once

#include "Game/gamestates.h"
#include "FrameAdvantage.h"
#include "FrameAdvantageWindow.h"
#include "Overlay/imgui_utils.h"

void FrameAdvantageWindow::Update()
{
	// Stays enabled between matches, but must not show up in any other mode, especially not online
	if (!isFrameHistoryEnabledInCurrentState())
	{
		return;
	}

	IWindow::Update();
}

void FrameAdvantageWindow::BeforeDraw()
{
	ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 18, ImGui::GetTextLineHeightWithSpacing() * 4.5f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(350, 250), ImGuiCond_FirstUseEver);
}

static void DrawPlayerColumn(const char* playerName, int gap, int advantage)
{
	const ImVec4 red(0.96f, 0.42f, 0.42f, 1.0f);
	const ImVec4 green(0.45f, 0.87f, 0.55f, 1.0f);
	const ImVec4 color = advantage > 0
		? green
		: advantage < 0 ? red : ImGui::GetStyleColorVec4(ImGuiCol_Text);

	ImGui::TextUnformatted(playerName);

	ImGui::TextDisabled("Gap:");
	ImGui::SameLine();
	ImGui::TextUnformatted(gap != -1 ? std::to_string(gap).c_str() : "-");

	ImGui::TextDisabled("Advantage:");
	ImGui::SameLine();
	ImGui::TextColored(color, advantage != 0 ? "%+d" : "%d", advantage);
}

void FrameAdvantageWindow::Draw()
{
	computeFramedataInteractions();

	ImGui::Columns(2, "columns_layout", true);
	DrawPlayerColumn("Player 1", playersInteraction.p1GapDisplay, playersInteraction.frameAdvantageToDisplay);
	ImGui::NextColumn();
	DrawPlayerColumn("Player 2", playersInteraction.p2GapDisplay, -playersInteraction.frameAdvantageToDisplay);
	ImGui::Columns(1);
}
