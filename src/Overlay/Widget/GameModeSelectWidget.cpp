#include "GameModeSelectWidget.h"

#include "Core/interfaces.h"

#include <imgui.h>

void GameModeSelectWidget()
{
	const int gameModesCount = g_interfaces.pGameModeManager->GetGameModesCount();
	const int rowsCount = (gameModesCount + 1) / 2;
	const float columnWidth = ImGui::GetFontSize() * 9;
	int describedGameMode = g_interfaces.pGameModeManager->GetActiveGameMode();

	ImGui::BeginGroup();
	ImGui::TextUnformatted("Select game mode:");

	for (int column = 0; column < 2; column++)
	{
		if (column > 0)
			ImGui::SameLine(0.0f, 0.0f);

		ImGui::BeginGroup();
		ImGui::Dummy(ImVec2(columnWidth, 0));

		for (int i = column * rowsCount; i < gameModesCount && i < (column + 1) * rowsCount; i++)
		{
			const std::string& gameModeName = g_interfaces.pGameModeManager->GetGameModeName((CustomGameMode)i);

			if (ImGui::RadioButton(gameModeName.c_str(), (int*)&g_interfaces.pGameModeManager->GetActiveGameModeRef(), i))
			{
				if (g_interfaces.pRoomManager->IsRoomFunctional())
				{
					g_interfaces.pOnlineGameModeManager->SetThisPlayerGameMode(g_interfaces.pGameModeManager->GetActiveGameMode());
					g_interfaces.pOnlineGameModeManager->SendGameModePacket();
				}
			}

			if (ImGui::IsItemHovered())
				describedGameMode = i;
		}

		ImGui::EndGroup();
	}

	// Description of the hovered mode, or of the selected one if none is hovered.
	// Has a fixed height, so that the window doesn't jump around while moving the mouse over the list
	const std::string& description = g_interfaces.pGameModeManager->GetGameModeDesc((CustomGameMode)describedGameMode);

	ImGui::BeginChild("GameModeDescription", ImVec2(columnWidth * 2, ImGui::GetTextLineHeightWithSpacing() * 6 + ImGui::GetStyle().WindowPadding.y), true);
	ImGui::PushTextWrapPos(0.0f);
	ImGui::TextUnformatted(description.empty() ? "The regular game, no changes" : description.c_str());
	ImGui::PopTextWrapPos();
	ImGui::EndChild();

	ImGui::EndGroup();
}
