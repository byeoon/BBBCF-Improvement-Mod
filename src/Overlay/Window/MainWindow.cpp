#include "MainWindow.h"

#include "FrameAdvantage/FrameAdvantage.h"
#include "HitboxOverlay.h"
#include "PaletteEditorWindow.h"
#include "FrameHistory/FrameHistoryWindow.h"
#include "FrameAdvantage/FrameAdvantageWindow.h"

#include "Core/Settings.h"
#include "Core/info.h"
#include "Core/interfaces.h"
#include "Core/utils.h"
#include "Game/characters.h"
#include "Game/gamestates.h"
#include "Overlay/imgui_utils.h"
#include "Overlay/Widget/ActiveGameModeWidget.h"
#include "Overlay/Widget/GameModeSelectWidget.h"
#include "Overlay/Widget/StageSelectWidget.h"

#include <sstream>

MainWindow::MainWindow(const std::string& windowTitle, bool windowClosable, WindowContainer& windowContainer, ImGuiWindowFlags windowFlags)
	: IWindow(windowTitle, windowClosable, windowFlags), m_pWindowContainer(&windowContainer)
{
	m_windowTitle = MOD_WINDOW_TITLE;
	m_windowTitle += " ";
	m_windowTitle += MOD_VERSION_NUM;

#ifdef _DEBUG
	m_windowTitle += " (DEBUG)";
#endif

	m_windowTitle += "###MainTitle"; // Set unique identifier
}

void MainWindow::BeforeDraw()
{
	ImGui::SetNextWindowPos(ImVec2(12, 20), ImGuiCond_FirstUseEver);

	// Relative to the font, so that every menu size works
	const float minWidth = ImGui::GetFontSize() * 23;
	ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, 0), ImVec2(FLT_MAX, FLT_MAX));
}

void MainWindow::Draw()
{
	DrawTabBar();
	ImGui::Separator();

	switch (m_currentTab)
	{
	case Tab_Match:
		DrawGameplaySettingSection();
		DrawCustomPalettesSection();
		break;

	case Tab_Training:
		DrawHitboxOverlaySection();
		DrawFrameHistorySection();
		DrawFrameAdvantageSection();
		DrawTrainingToolsSection();
		break;

	case Tab_Online:
		DrawOnlineSection();
		DrawAvatarSection();
		DrawReplayUploadSection();
		break;

	case Tab_Settings:
		DrawGeneralSection();
		DrawControllerSettingSection();
		DrawLoadedSettingsValuesSection();
		DrawUtilButtons();
		break;
	}

	SaveFrameHistorySettings();

	ImGui::Separator();
	DrawFooter();
}

void MainWindow::DrawTabBar()
{
	static const char* const tabNames[Tab_COUNT] = { "Match", "Training", "Online", "Settings" };

	const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
	const float labelWidth = ImGui::CalcTextSize("Settings").x + ImGui::GetStyle().FramePadding.x * 2;
	const float evenWidth = (ImGui::GetFontSize() * 23 - ImGui::GetStyle().WindowPadding.x * 2 - spacing * (Tab_COUNT - 1)) / Tab_COUNT;
	const float width = labelWidth > evenWidth ? labelWidth : evenWidth;

	for (int i = 0; i < Tab_COUNT; i++)
	{
		if (i > 0)
			ImGui::SameLine(0, spacing);

		if (ImGui::TabButton(tabNames[i], m_currentTab == i, ImVec2(width, 0)))
			m_currentTab = i;
	}
}

void MainWindow::DrawFooter() const
{
	ImGui::TextDisabled("%s menu   %s online   %s HUD",
		Settings::settingsIni.togglebutton.c_str(),
		Settings::settingsIni.toggleOnlineButton.c_str(),
		Settings::settingsIni.toggleHUDbutton.c_str());
}

void MainWindow::DrawGameplaySettingSection() const
{
	if (!ImGui::CollapsingHeader("Gameplay", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	if (!isInMatch() && !isOnVersusScreen() && !isOnReplayMenuScreen() && !isOnCharacterSelectionScreen())
	{
		ImGui::UnavailableText("Available in a match, on the character selection screen and in the replay menu.");
		return;
	}

	if (isStageSelectorEnabledInCurrentState())
	{
		StageSelectWidget();
	}

	ActiveGameModeWidget();

	if (isGameModeSelectorEnabledInCurrentState())
	{
		bool isThisPlayerSpectator = g_interfaces.pRoomManager->IsRoomFunctional() && g_interfaces.pRoomManager->IsThisPlayerSpectator();

		if (!isThisPlayerSpectator)
		{
			GameModeSelectWidget();
		}
	}

	if (isInMatch() && g_gameVals.pIsHUDHidden)
	{
		// It's a bitfield, only touch the lowest bit
		bool isHudHidden = (*g_gameVals.pIsHUDHidden & 1) != 0;

		if (ImGui::Checkbox("Hide HUD", &isHudHidden))
		{
			*g_gameVals.pIsHUDHidden ^= 1;
		}
	}
}

void MainWindow::DrawCustomPalettesSection() const
{
	if (!ImGui::CollapsingHeader("Palettes", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	PaletteEditorWindow* paletteEditor = m_pWindowContainer->GetWindow<PaletteEditorWindow>(WindowType_PaletteEditor);

	if (isInMatch())
	{
		paletteEditor->ShowAllPaletteSelections("Main");
	}
	else
	{
		ImGui::UnavailableText("Start a match to choose palettes.");
	}

	if (isPaletteEditingEnabledInCurrentState())
	{
		if (ImGui::Button("Palette editor"))
			paletteEditor->ToggleOpen();
	}
	else
	{
		ImGui::DisabledButton("Palette editor");
		ImGui::HoverTooltip("Available in training and local versus matches");
	}

	ImGui::SameLine();
	paletteEditor->ShowReloadAllPalettesButton();
	ImGui::SameLine();
	paletteEditor->ShowOpenPaletteFolderButton();
}

void MainWindow::DrawHitboxOverlaySection() const
{
	if (!ImGui::CollapsingHeader("Hitboxes", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	if (!isHitboxOverlayEnabledInCurrentState())
	{
		ImGui::UnavailableText("Available in training, local versus and replay matches.");
		return;
	}

	HitboxOverlay* hitboxOverlay = m_pWindowContainer->GetWindow<HitboxOverlay>(WindowType_HitboxOverlay);
	bool isOpen = hitboxOverlay->IsOpen();

	if (ImGui::Checkbox("Show hitboxes", &isOpen))
	{
		hitboxOverlay->ToggleOpen();
		g_gameVals.isFrameFrozen = false;
	}

	if (!isOpen)
		return;

	if (!g_interfaces.player1.IsCharDataNullPtr() && !g_interfaces.player2.IsCharDataNullPtr())
	{
		const CharData* const players[2] = { g_interfaces.player1.GetData(), g_interfaces.player2.GetData() };
		const char* const labels[2] = { "Player 1", "Player 2" };

		for (int i = 0; i < 2; i++)
		{
			ImGui::Checkbox(labels[i], &hitboxOverlay->drawCharacterHitbox[i]);
			ImGui::HoverTooltip(getCharacterNameByIndexA(players[i]->charIndex).c_str());
			ImGui::SameLine();
			ImGui::TextDisabled("%s", players[i]->currentAction);
		}
	}

	ImGui::Spacing();
	ImGui::Checkbox("Hitbox / hurtbox", &hitboxOverlay->drawHitboxHurtbox);
	ImGui::Checkbox("Origin", &hitboxOverlay->drawOriginLine);
	ImGui::SameLine();
	ImGui::ShowHelpMarker("The point in space where your character resides. \nImportant!: This is a single point, the render is composed of two lines to facilitate viewing, the actual point is where the two lines touch.");
	ImGui::Checkbox("Collision", &hitboxOverlay->drawCollisionBoxes);
	ImGui::SameLine();
	ImGui::ShowHelpMarker("Defines collision between objects/characters. Also used for throw range checks.");
	ImGui::Checkbox("Throw / move range", &hitboxOverlay->drawRangeCheckBoxes);
	ImGui::SameLine();
	ImGui::ShowHelpMarker("Throw Range Box(yellow): All throws require the throw range check. In order to pass this check the throw range box must overlap target's  collision box.\n\nMove Range Box(green): All throws and some moves require the move range check. In order to pass this check the move range box must overlap the target's origin point.\n\n\n\nHow do throws connect?\n\nIn order for a throw to connect you must satisfy the following conditions:\n1: Both players must be on the ground or in the air. This is decided by their origin position, not sprite.\n2: You must pass the move range check.\n3: You must pass the throw range check.\n4: The hitbox of the throw must overlap the hurtbox of the target.\n5: The target must not be throw immune.\n");

	ImGui::PushItemWidth(ImGui::GetFontSize() * 10);
	hitboxOverlay->DrawRectThicknessSlider();
	hitboxOverlay->DrawRectFillTransparencySlider();
	ImGui::PopItemWidth();

	ImGui::Spacing();
	ImGui::Checkbox("Freeze frame", &g_gameVals.isFrameFrozen);
	ImGui::HoverTooltip(("Hotkey: " + Settings::settingsIni.freezeFrameKeybind).c_str());

	if (!g_gameVals.pFrameCount)
		return;

	ImGui::SameLine();
	ImGui::TextDisabled("Frame %u", *g_gameVals.pFrameCount);
	ImGui::SameLine();

	if (ImGui::SmallButton("Reset"))
	{
		*g_gameVals.pFrameCount = 0;
		g_gameVals.framesToReach = 0;
	}
	ImGui::HoverTooltip("Reset the frame counter");

	if (g_gameVals.isFrameFrozen)
	{
		if (ImGui::Button("Step"))
		{
			g_gameVals.framesToReach = *g_gameVals.pFrameCount + hitboxOverlay->framesToStep;
		}
		ImGui::HoverTooltip(("Hotkey: " + Settings::settingsIni.stepFramesKeybind).c_str());

		ImGui::SameLine();
		ImGui::PushItemWidth(ImGui::GetFontSize() * 10);
		ImGui::SliderInt("##frames_to_step", &hitboxOverlay->framesToStep, 1, 60, "%.0f frame(s)");
		ImGui::PopItemWidth();
	}
}

void MainWindow::DrawFrameHistorySection()
{
	if (!ImGui::CollapsingHeader("Frame history"))
		return;

	if (!isFrameHistoryEnabledInCurrentState())
	{
		ImGui::UnavailableText("Available in training and replay matches.");
		return;
	}

	if (g_interfaces.player1.IsCharDataNullPtr() || g_interfaces.player2.IsCharDataNullPtr())
	{
		ImGui::UnavailableText("The characters are not loaded.");
		return;
	}

	FrameHistoryWindow* frameHistWin = m_pWindowContainer->GetWindow<FrameHistoryWindow>(WindowType_FrameHistory);
	bool isOpen = frameHistWin->IsOpen();

	if (ImGui::Checkbox("Show frame history", &isOpen))
	{
		frameHistWin->ToggleOpen();
	}
	ImGui::SameLine();
	ImGui::ShowHelpMarker(
		"Shows a column of boxes for each non-idle frame.\n\n"
		"First row, player state:\n"
		" - Startup: green\n"
		" - Active: red\n"
		" - Recovery: blue\n"
		" - Blockstun: yellow\n"
		" - Hitstun: purple\n"
		" - Hard landing recovery: blush\n"
		" - Special, hard to classify (e.g. dashes): aquamarine\n\n"
		"Second row, invulnerability (white) and guard point / armor (brown). The position shows the attribute:\n"
		" - Head: top\n"
		" - Body: middle\n"
		" - Foot: bottom\n"
		" - Projectile: left\n"
		" - Throw: right");

	ImGui::Checkbox("Auto reset", &frameHistWin->resetting);
	ImGui::SameLine();
	ImGui::ShowHelpMarker("Start over when a new action begins after both players were idle. Turn it off to keep the previous frames.");

	ImGui::PushItemWidth(ImGui::GetFontSize() * 10);
	m_frameHistorySettingsChanged |= ImGui::SliderFloat("Box width", &frameHistWin->width, 1.0f, 100.0f, "%.0f");
	m_frameHistorySettingsChanged |= ImGui::SliderFloat("Box height", &frameHistWin->height, 1.0f, 100.0f, "%.0f");
	m_frameHistorySettingsChanged |= ImGui::SliderFloat("Spacing", &frameHistWin->spacing, 1.0f, 100.0f, "%.0f");
	ImGui::PopItemWidth();
}

void MainWindow::SaveFrameHistorySettings()
{
	// Saving rewrites the whole settings.ini, so wait until the slider is released instead of doing it on every frame of the drag
	if (!m_frameHistorySettingsChanged || ImGui::IsAnyItemActive())
		return;

	const FrameHistoryWindow* frameHistWin = m_pWindowContainer->GetWindow<FrameHistoryWindow>(WindowType_FrameHistory);
	Settings::changeSetting("FrameHistoryWidth", std::to_string(frameHistWin->width));
	Settings::changeSetting("FrameHistoryHeight", std::to_string(frameHistWin->height));
	Settings::changeSetting("FrameHistorySpacing", std::to_string(frameHistWin->spacing));
	m_frameHistorySettingsChanged = false;
}

void MainWindow::DrawFrameAdvantageSection() const
{
	if (!ImGui::CollapsingHeader("Frame advantage"))
		return;

	// Same requirements as the frame history: training or replay match
	if (!isFrameHistoryEnabledInCurrentState())
	{
		ImGui::UnavailableText("Available in training and replay matches.");
		return;
	}

	if (!g_gameVals.pEntityList)
		return;

	IWindow* frameAdvantageWindow = m_pWindowContainer->GetWindow(WindowType_FrameAdvantage);
	bool isOpen = frameAdvantageWindow->IsOpen();

	if (ImGui::Checkbox("Show frame advantage", &isOpen))
	{
		frameAdvantageWindow->ToggleOpen();
	}

	ImGui::Checkbox("Advantage on stagger hit", &idleActionToggles.ukemiStaggerHit);
}

void MainWindow::DrawTrainingToolsSection() const
{
	ImGui::Spacing();

	if (ImGui::Button("States and playback"))
	{
		m_pWindowContainer->GetWindow(WindowType_Scr)->ToggleOpen();
	}
	ImGui::HoverTooltip("Dummy actions, playback slots, save states, replay takeover and local replays");

	if (g_gameVals.pGameMode && *g_gameVals.pGameMode == GameMode_ReplayTheater)
	{
		ImGui::SameLine();

		if (ImGui::Button("Replay rewind"))
			m_pWindowContainer->GetWindow(WindowType_ReplayRewind)->ToggleOpen();
	}
}

void MainWindow::DrawOnlineSection() const
{
	const std::string currentPlayersCount = g_interfaces.pSteamApiHelper ? g_interfaces.pSteamApiHelper->GetCurrentPlayersCountString() : "<No data>";

	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Players in game:");
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(0.45f, 0.87f, 0.55f, 1.0f), "%s", currentPlayersCount.c_str());
	ImGui::SameLine();

	if (ImGui::Button("Room window"))
	{
		m_pWindowContainer->GetWindow(WindowType_Room)->ToggleOpen();
	}
}

void MainWindow::DrawAvatarSection() const
{
	if (!ImGui::CollapsingHeader("Avatar", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	if (!g_gameVals.playerAvatarAddr || !g_gameVals.playerAvatarColAddr || !g_gameVals.playerAvatarAcc1 || !g_gameVals.playerAvatarAcc2)
	{
		ImGui::UnavailableText("Enter network mode once to change your avatar.");
		return;
	}

	ImGui::PushItemWidth(ImGui::GetFontSize() * 13);
	ImGui::SliderInt("Avatar", g_gameVals.playerAvatarAddr, 0, 0x2F);
	ImGui::SliderInt("Color", g_gameVals.playerAvatarColAddr, 0, 0x3);
	ImGui::SliderByte("Accessory 1", g_gameVals.playerAvatarAcc1, 0, 0xCF);
	ImGui::SliderByte("Accessory 2", g_gameVals.playerAvatarAcc2, 0, 0xCF);
	ImGui::PopItemWidth();
}

void MainWindow::DrawReplayUploadSection() const
{
	if (!ImGui::CollapsingHeader("Replay database", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	const bool isUploadEnabled = g_modVals.uploadReplayData == 1;

	ImGui::AlignTextToFramePadding();
	ImGui::Text("Automatic upload: %s", isUploadEnabled ? "on" : "off");
	ImGui::SameLine();

	if (ImGui::Button("Change"))
	{
		m_pWindowContainer->GetWindow(WindowType_ReplayDBPopup)->ToggleOpen();
	}

	ImGui::ButtonUrl("Open replay database", REPLAY_DB_FRONTEND);
}

void MainWindow::DrawGeneralSection() const
{
	if (!g_gameVals.pGameMoney)
		return;

	ImGui::PushItemWidth(ImGui::GetFontSize() * 10);

	if (ImGui::InputInt("Game money (P$)", g_gameVals.pGameMoney, 1000, 10000) && *g_gameVals.pGameMoney < 0)
	{
		*g_gameVals.pGameMoney = 0;
	}

	ImGui::PopItemWidth();
}

void MainWindow::DrawControllerSettingSection() const
{
	static bool controller_position_swapped = false;

	if (ImGui::Checkbox("Swap controller positions", &controller_position_swapped))
	{
		//make the battle_key_controller into a proper struck later
		char*** battle_key_controller = (char***)(GetBbcfBaseAdress() + 0x8929c8);
		char** menu_control_p1 = (char**)((char*)*battle_key_controller + 0x10);
		char** menu_control_p2 = (char**)((char*)*battle_key_controller + 0x14);
		char** unknown_p1 = (char**)((char*)*battle_key_controller + 0x1C);
		char** unknown_p2 = (char**)((char*)*battle_key_controller + 0x20);
		char** char_control_p1 = (char**)((char*)*battle_key_controller + 0x24);
		char** char_control_p2 = (char**)((char*)*battle_key_controller + 0x28);
		std::swap(*menu_control_p1, *menu_control_p2);
		std::swap(*char_control_p1, *char_control_p2);
		std::swap(*unknown_p1, *unknown_p2);
	}
	ImGui::SameLine();
	ImGui::ShowHelpMarker("Swaps the P1 and P2 controllers. Lets you play locally with one controller and a keyboard: the controller is forced to P2, while the keyboard is always P1.");
}

void MainWindow::DrawUtilButtons() const
{
	if (ImGui::Button("Log"))
	{
		m_pWindowContainer->GetWindow(WindowType_Log)->ToggleOpen();
	}

	ImGui::SameLine();
	ImGui::ButtonUrl("GitHub", MOD_LINK_GITHUB);

#ifdef _DEBUG
	ImGui::SameLine();
	if (ImGui::Button("Debug"))
	{
		m_pWindowContainer->GetWindow(WindowType_Debug)->ToggleOpen();
	}
#endif
}

void MainWindow::DrawLoadedSettingsValuesSection() const
{
	if (!ImGui::CollapsingHeader("Loaded settings.ini values"))
		return;

	// Not using ImGui columns here because they are bugged if the window has always_autoresize flag. The window 
	// starts extending to infinity, if the left edge of the window touches any edges of the screen

	std::ostringstream oss;

	ImGui::BeginChild("loaded_settings", ImVec2(0, ImGui::GetFontSize() * 18), true, ImGuiWindowFlags_HorizontalScrollbar);

	//X-Macro
#define SETTING(_type, _var, _inistring, _defaultval) \
	oss << " " << _inistring; \
	ImGui::TextUnformatted(oss.str().c_str()); ImGui::SameLine(ImGui::GetWindowWidth() * 0.6f); \
	oss.str(""); \
	oss << "= " << Settings::settingsIni.##_var; \
	ImGui::TextUnformatted(oss.str().c_str()); ImGui::Separator(); \
	oss.str("");
#include "Core/settings.def"
#undef SETTING

	ImGui::EndChild();
}
