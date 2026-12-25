#include "UpdateNotifierWindow.h"

#include "Core/info.h"
#include "Overlay/imgui_utils.h"
#include "Web/update_check.h"


void UpdateNotifierWindow::BeforeDraw()
{
	ImGui::SetNextWindowPosCenter(ImGuiCond_Once);
	ImGui::SetNextWindowSizeConstraints(ImVec2(ImGui::GetFontSize() * 28, 0), ImVec2(FLT_MAX, FLT_MAX));
}

void UpdateNotifierWindow::Draw()
{
	ImGui::TextAlignedHorizontalCenter("BBCF Improvement Mod %s has been released!", GetNewVersionNum().c_str());
	ImGui::Spacing();

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 7));

	const ImVec2 buttonSize = ImVec2(ImGui::GetFontSize() * 9, 0);
	ImGui::AlignItemHorizontalCenter(buttonSize.x);
	if (ImGui::ButtonUrl("Download", MOD_LINK_GITHUB, buttonSize))
	{
		Close();
	}

	ImGui::AlignItemHorizontalCenter(buttonSize.x);
	if (ImGui::Button("Remind me later", buttonSize))
	{
		Close();
	}

	ImGui::PopStyleVar();

	ImGui::Spacing();
}
