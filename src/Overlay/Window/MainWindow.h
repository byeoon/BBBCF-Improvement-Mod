#pragma once
#include "IWindow.h"

#include "Overlay/WindowContainer/WindowContainer.h"

class MainWindow : public IWindow
{
public:
	MainWindow(const std::string& windowTitle, bool windowClosable,
		WindowContainer& windowContainer, ImGuiWindowFlags windowFlags = 0);

	~MainWindow() override = default;

protected:
	void BeforeDraw() override;
	void Draw() override;

private:
	enum Tab_
	{
		Tab_Match,
		Tab_Training,
		Tab_Online,
		Tab_Settings,
		Tab_COUNT
	};

	void DrawTabBar();
	void DrawFooter() const;

	// Match
	void DrawGameplaySettingSection() const;
	void DrawCustomPalettesSection() const;

	// Training
	void DrawHitboxOverlaySection() const;
	void DrawFrameHistorySection();
	void DrawFrameAdvantageSection() const;
	void DrawTrainingToolsSection() const;

	// Online
	void DrawOnlineSection() const;
	void DrawAvatarSection() const;
	void DrawReplayUploadSection() const;

	// Settings
	void DrawGeneralSection() const;
	void DrawControllerSettingSection() const;
	void DrawLoadedSettingsValuesSection() const;
	void DrawUtilButtons() const;

	void SaveFrameHistorySettings();

	WindowContainer* m_pWindowContainer = nullptr;
	int m_currentTab = Tab_Match;
	bool m_frameHistorySettingsChanged = false;
};
