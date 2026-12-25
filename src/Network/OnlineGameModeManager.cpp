#include "OnlineGameModeManager.h"

#include "Core/logger.h"

OnlineGameModeManager::OnlineGameModeManager(GameModeManager* pGameModeManager, RoomManager* pRoomManager)
	: m_pGameModeManager(pGameModeManager), m_pRoomManager(pRoomManager),
	m_player1GameModeChoice(CustomGameMode_None), m_player2GameModeChoice(CustomGameMode_None)
{
}

void OnlineGameModeManager::SendGameModePacket()
{
	LOG(2, "OnlineGameModeManager::SendGameModePacket\n");

	if (m_pRoomManager->IsThisPlayerSpectator())
		return;

	uint16_t thisPlayerMatchPlayerIndex = m_pRoomManager->GetThisPlayerMatchPlayerIndex();
	CustomGameMode selectedGameMode = m_pGameModeManager->GetActiveGameMode();

	const bool isForkOnlyMode = selectedGameMode >= CUSTOM_GAME_MODE_FIRST_FORK_ONLY;

	// The original mod doesn't validate the received id and would read out of bounds on a mode it doesn't have.
	// Tell everyone "Normal" first, then send the real choice in a packet that only this fork understands.
	CustomGameMode commonGameMode = isForkOnlyMode ? CustomGameMode_None : selectedGameMode;
	Packet packet = Packet(&commonGameMode, sizeof(CustomGameMode), PacketType_GameMode, thisPlayerMatchPlayerIndex);
	m_pRoomManager->SendPacketToSameMatchIMPlayers(&packet);

	if (isForkOnlyMode)
	{
		Packet forkPacket = Packet(&selectedGameMode, sizeof(CustomGameMode), PacketType_ForkGameMode, thisPlayerMatchPlayerIndex);
		m_pRoomManager->SendPacketToSameMatchIMPlayers(&forkPacket);
	}
}

void OnlineGameModeManager::RecvGameModePacket(Packet* packet)
{
	LOG(2, "OnlineGameModeManager::RecvGameModePacket\n");

	if (packet->dataSize < 1 || packet->data[0] >= CustomGameMode_COUNT)
	{
		LOG(2, "Unknown game mode received\n");
		return;
	}

	uint16_t matchPlayerIndex = m_pRoomManager->GetPlayerMatchPlayerIndexByRoomMemberIndex(packet->roomMemberIndex);
	CustomGameMode selectedGameMode = (CustomGameMode)packet->data[0];
	CustomGameMode* pOtherPlayerGameModeChoice = matchPlayerIndex == 0 ? &m_player1GameModeChoice : &m_player2GameModeChoice;

	*pOtherPlayerGameModeChoice = selectedGameMode;
}

void OnlineGameModeManager::SetThisPlayerGameMode(CustomGameMode gameMode)
{
	LOG(2, "OnlineGameModeManager::SetThisPlayerGameMode\n");

	if (m_pRoomManager->IsThisPlayerSpectator())
		return;

	uint16_t thisPlayerMatchPlayerIndex = m_pRoomManager->GetThisPlayerMatchPlayerIndex();
	CustomGameMode* pThisPlayerGameModeChoice = thisPlayerMatchPlayerIndex == 0 ? &m_player1GameModeChoice : &m_player2GameModeChoice;

	*pThisPlayerGameModeChoice = gameMode;
}

const CustomGameMode OnlineGameModeManager::GetSettledGameModeChoice() const
{
	if (m_player1GameModeChoice == m_player2GameModeChoice)
		return m_player1GameModeChoice;

	return CustomGameMode_None;
}

void OnlineGameModeManager::ClearPlayerGameModeChoices()
{
	LOG(2, "OnlineGameModeManager::ClearPlayerGameModeChoices\n");

	m_player1GameModeChoice = CustomGameMode_None;
	m_player2GameModeChoice = CustomGameMode_None;
}

void OnlineGameModeManager::OnMatchInit()
{
	LOG(2, "OnlineGameModeManager::OnMatchInit\n");

	// Set if both players settled on the same gamemode

	CustomGameMode gameModeToActivate = m_player1GameModeChoice == m_player2GameModeChoice
		? m_player1GameModeChoice
		: CustomGameMode_None;

	m_pGameModeManager->SetActiveGameMode(gameModeToActivate);
}