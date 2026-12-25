//! Skovmark: the Feltradio M/60 is taken off the webbing, put on the ground and deployed there as a spawn point.
//! While it is deployed it is not offered in the inventory's list of things on the ground
//! (the game does the same with its own deployed radios).
modded class SCR_UniversalInventoryStorageComponent
{
	//------------------------------------------------------------------------------------------------
	override protected bool ShouldHideInVicinity()
	{
		SCR_BaseDeployableInventoryItemComponent deployable = SCR_BaseDeployableInventoryItemComponent.Cast(GetOwner().FindComponent(SCR_BaseDeployableInventoryItemComponent));
		if (deployable && deployable.IsDeployed())
			return true;

		return super.ShouldHideInVicinity();
	}
}

//! The radio can only be deployed when it lies on the ground by itself, not while it sits on a webbing or in a backpack
modded class SCR_RestrictedDeployableSpawnPointComponent
{
	//------------------------------------------------------------------------------------------------
	protected bool SKV_IsStowedRadio()
	{
		if (!SKV_WebbingRadio.IsWebbingRadio(GetOwner()))
			return false;

		InventoryItemComponent item = InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
		return item && item.GetParentSlot();
	}

	//------------------------------------------------------------------------------------------------
	override void Deploy(IEntity userEntity, bool reload = false)
	{
		if (SKV_IsStowedRadio())
			return;

		super.Deploy(userEntity, reload);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanDeployBeShown(notnull IEntity userEntity)
	{
		if (SKV_IsStowedRadio())
			return false;

		return super.CanDeployBeShown(userEntity);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: which players may spawn on this radio
	//! \param[in] wholeFaction true for every group of the faction, false for the group that deployed it only
	void SKV_SetOpenToFaction(bool wholeFaction)
	{
		m_bAllowAllGroupsToSpawn = wholeFaction;

		SCR_RestrictedDeployableSpawnPoint spawnPoint = SCR_RestrictedDeployableSpawnPoint.Cast(m_SpawnPoint);
		if (spawnPoint)
			spawnPoint.SetAllowAllGroupsToSpawn(wholeFaction);
	}
}

//! The name in the spawn list and on the map: the squad's name from the squad menu, or 'Rally Point' when the radio is open to the whole faction.
//! Every player's own game looks the name up, so its text filter and the player's settings for texts written by others still count.
modded class SCR_RestrictedDeployableSpawnPoint
{
	protected static const FactionKey SKV_FACTION = "SKV";
	protected static const string SKV_FACTION_POINT_NAME = "Rally Point";

	//------------------------------------------------------------------------------------------------
	override string GetSpawnPointName()
	{
		if (GetFactionKey() != SKV_FACTION)
			return super.GetSpawnPointName();

		if (m_bAllowAllGroupsToSpawn)
			return SKV_FACTION_POINT_NAME;

		SCR_AIGroup group;
		SCR_GroupsManagerComponent groupsManager = SCR_GroupsManagerComponent.GetInstance();
		if (groupsManager)
			group = groupsManager.FindGroup(m_iGroupID);

		if (!group)
			return super.GetSpawnPointName();

		string customName = group.GetCustomName();
		if (!SCR_StringHelper.IsEmptyOrWhiteSpace(customName))
			return customName;

		// no name written: the name the squad menu shows by default
		string company, platoon, squad, character, format;
		group.GetCallsigns(company, platoon, squad, character, format);
		if (format.IsEmpty())
			return super.GetSpawnPointName();

		return WidgetManager.Translate(format, company, platoon, squad, character);
	}

	//------------------------------------------------------------------------------------------------
	//! A squad's radio is for that squad and for players who picked the Platoon Leader in the spawn menu
	override bool IsSpawnPointVisibleForPlayer(int pid)
	{
		if (super.IsSpawnPointVisibleForPlayer(pid))
			return true;

		return GetFactionKey() == SKV_FACTION && SCR_PlayerLoadoutComponent.SKV_IsPlatoonLeaderPicked(pid);
	}

	//------------------------------------------------------------------------------------------------
	//! The squad was renamed while its radio is deployed: open spawn lists and maps show the new name
	protected void SKV_OnGroupNameChanged(SCR_AIGroup group)
	{
		if (group && group.GetGroupID() == m_iGroupID)
			OnSpawnPointNameChanged.Invoke(GetRplId(), GetSpawnPointName());
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		SCR_AIGroup.GetOnCustomNameChanged().Insert(SKV_OnGroupNameChanged);
	}

	//------------------------------------------------------------------------------------------------
	void ~SCR_RestrictedDeployableSpawnPoint()
	{
		SCR_AIGroup.GetOnCustomNameChanged().Remove(SKV_OnGroupNameChanged);
	}
}

//! 'Deploy radio': every soldier may carry the radio and talk on it, only the Squad Leader and the Platoon Leader may deploy it.
//! It goes by the soldier's role labels, which the game also keeps in saved arsenal loadouts.
//! The check sits here and not in Deploy(), because the game also deploys a radio again by itself when a Game Master changes the spawn settings.
class SKV_DeployRadioAction : SCR_DeployInventoryItemRestrictedAction
{
	protected static const string SKV_LEADERS_ONLY = "Squad or Platoon Leader only";

	//------------------------------------------------------------------------------------------------
	static bool SKV_HasRole(IEntity user, EEditableEntityLabel role)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		array<EEditableEntityLabel> labels = {};
		character.GetCharacterLabels(labels);
		return labels.Contains(role);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!SKV_HasRole(user, EEditableEntityLabel.ROLE_LEADER))
		{
			SetCannotPerformReason(SKV_LEADERS_ONLY);
			return false;
		}

		return super.CanBePerformedScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!SKV_HasRole(pUserEntity, EEditableEntityLabel.ROLE_LEADER))
			return;

		// the Platoon Leader's radio is for every Skovmark group, the Squad Leader's for the own group
		SCR_RestrictedDeployableSpawnPointComponent radio = SCR_RestrictedDeployableSpawnPointComponent.Cast(m_DeployableItemComp);
		if (radio && !radio.IsDeployed())
			radio.SKV_SetOpenToFaction(SKV_HasRole(pUserEntity, EEditableEntityLabel.ROLE_SKV_PLATOON_LEADER));

		super.PerformAction(pOwnerEntity, pUserEntity);
	}
}
