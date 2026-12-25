//! Skovmark: the Platoon Leader may spawn on the deployed radio of every squad.
//! A dead player has no soldier to check, so it goes by the role picked in the spawn menu.
modded class SCR_PlayerLoadoutComponent
{
	//! The saved arsenal loadout of this player is a Platoon Leader (known to the server and to the player)
	protected bool m_bSKV_SavedPlatoonLeader;

	//------------------------------------------------------------------------------------------------
	//! \param[in] playerId
	//! \return true if the player picked the Platoon Leader, or a saved arsenal loadout of one
	static bool SKV_IsPlatoonLeaderPicked(int playerId)
	{
		PlayerController playerController = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!playerController)
			return false;

		SCR_PlayerLoadoutComponent loadoutComponent = SCR_PlayerLoadoutComponent.Cast(playerController.FindComponent(SCR_PlayerLoadoutComponent));
		return loadoutComponent && loadoutComponent.SKV_IsPlatoonLeader();
	}

	//------------------------------------------------------------------------------------------------
	protected bool SKV_IsPlatoonLeader()
	{
		SCR_BasePlayerLoadout loadout = GetLoadout();
		if (!loadout)
			return false;

		if (SCR_PlayerArsenalLoadout.Cast(loadout))
			return m_bSKV_SavedPlatoonLeader;

		ResourceName soldier = loadout.GetLoadoutResource();
		if (soldier.IsEmpty())
			return false;

		SCR_EditableEntityUIInfo info = SCR_EditableEntityUIInfo.ExtractEditableUIInfoFromPrefab(soldier);
		return info && info.HasEntityLabel(EEditableEntityLabel.ROLE_SKV_PLATOON_LEADER);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the player's saved arsenal loadout changed, or the player came back to the server. Only the server knows what is in it.
	override void DoSetPlayerHasLoadout(bool loadoutValid, bool loadoutChanged, bool notification)
	{
		m_bSKV_SavedPlatoonLeader = loadoutValid && SKV_IsSavedPlatoonLeader_S();
		Rpc(SKV_RpcSavedPlatoonLeader_O, m_bSKV_SavedPlatoonLeader);

		super.DoSetPlayerHasLoadout(loadoutValid, loadoutChanged, notification);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void SKV_RpcSavedPlatoonLeader_O(bool savedPlatoonLeader)
	{
		m_bSKV_SavedPlatoonLeader = savedPlatoonLeader;
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the role labels the game keeps in the saved loadout
	protected bool SKV_IsSavedPlatoonLeader_S()
	{
		SCR_ArsenalManagerComponent arsenalManager;
		if (!SCR_ArsenalManagerComponent.GetArsenalManager(arsenalManager))
			return false;

		SCR_ArsenalPlayerLoadout savedLoadout;
		if (!arsenalManager.GetPlayerArsenalLoadout(SCR_PlayerIdentityUtils.GetPlayerIdentityId(GetPlayerId()), savedLoadout))
			return false;

		JsonLoadContext context = new JsonLoadContext();
		if (!context.LoadFromString(savedLoadout.loadout) || !context.StartObject(SCR_PlayerArsenalLoadout.ARSENALLOADOUT_KEY))
			return false;

		array<EEditableEntityLabel> loadoutLabels = {};
		return context.Read(loadoutLabels) && loadoutLabels.Contains(EEditableEntityLabel.ROLE_SKV_PLATOON_LEADER);
	}
}

//! Another role was picked in the open spawn menu: show the radios that role may use, take the others away
modded class SCR_DeployMenuMain
{
	//------------------------------------------------------------------------------------------------
	override protected void OnPlayerLoadoutResponse(SCR_PlayerLoadoutComponent component, int loadoutIndex, bool response)
	{
		super.OnPlayerLoadoutResponse(component, loadoutIndex, response);
		if (!response)
			return;

		Faction faction = SCR_FactionManager.SGetLocalPlayerFaction();
		if (!faction || faction.GetFactionKey() != "SKV")
			return;

		if (m_UIElementContainer)
			m_UIElementContainer.SKV_RefreshSpawnPoints();

		// the map only moves to a selected point once a first point was set
		if (m_MapEntity && m_MapEntity.IsOpen())
			m_bInitialSpawnPointSet = true;

		if (m_SpawnPointRequestUIHandler)
			m_SpawnPointRequestUIHandler.SKV_RefreshSpawnPoints();
	}
}

//! The box with the name of the selected spawn point
modded class SCR_SpawnPointSpinBox
{
	//------------------------------------------------------------------------------------------------
	//! The game leaves the last name standing when the list gets empty
	void SKV_ClearText()
	{
		if (m_wText)
			m_wText.SetText(string.Empty);
	}
}

//! The list of spawn points in the spawn menu
modded class SCR_SpawnPointRequestUIComponent
{
	//------------------------------------------------------------------------------------------------
	void SKV_RefreshSpawnPoints()
	{
		if (!m_SpawnPointSelector)
			return;

		UpdateRelevantSpawnPoints();

		// the selected radio may just have left the list
		RplId selected = RplId.Invalid();
		if (!m_SpawnPointSelector.IsEmpty())
		{
			int index = m_SpawnPointSelector.GetCurrentIndex();
			if (index < 0 || index >= m_SpawnPointSelector.m_aElementNames.Count())
				index = 0;

			selected = m_SpawnPointSelector.GetSpawnPointId(index);
		}
		else
		{
			m_SpawnPointSelector.SKV_ClearText();
		}

		if (selected != m_SelectedSpawnPointId)
			SetSpawnPoint(selected);
	}
}

//! The spawn points on the map of the spawn menu
modded class SCR_MapUIElementContainer
{
	//------------------------------------------------------------------------------------------------
	void SKV_RefreshSpawnPoints()
	{
		if (!m_bShowSpawnPoints || !m_PlyFactionAffilComp)
			return;

		Faction faction = m_PlyFactionAffilComp.GetAffiliatedFaction();
		if (!faction)
			return;

		int playerId = SCR_PlayerController.GetLocalPlayerId();
		array<RplId> hidden = {};
		foreach (Widget w, SCR_MapUIElement element : m_mIcons)
		{
			SCR_MapUISpawnPoint icon = SCR_MapUISpawnPoint.Cast(element);
			if (!icon)
				continue;

			SCR_SpawnPoint spawnPoint = SCR_SpawnPoint.GetSpawnPointByRplId(icon.GetSpawnPointId());
			if (spawnPoint && !spawnPoint.IsSpawnPointVisibleForPlayer(playerId))
				hidden.Insert(icon.GetSpawnPointId());
		}

		foreach (RplId id : hidden)
			HideSpawnPoint(id);

		foreach (SCR_SpawnPoint factionPoint : SCR_SpawnPoint.GetSpawnPointsForFaction(faction.GetFactionKey()))
		{
			if (!FindSpawnPoint(factionPoint.GetRplId()))
				AddSpawnPoint(factionPoint);
		}

		UpdateIcons();
	}
}
