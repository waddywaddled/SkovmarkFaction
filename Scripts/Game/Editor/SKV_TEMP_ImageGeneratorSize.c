//! TEMPORARY (2026-12-20): lets the vanilla GM preview-image generator run at the current play resolution
//! (vanilla world wants 1600x1200, which does not fit a 1080p screen). Shots are cropped to 4:3 afterwards.
//! Delete this file after the images are made.
#ifdef WORKBENCH
modded class SCR_EditorImageGeneratorEntity
{
	override protected bool Init()
	{
		if (m_iInit == 1 && GetGame() && GetGame().GetWorkspace())
		{
			m_iImageWidth = GetGame().GetWorkspace().GetWidth();
			m_iImageHeight = GetGame().GetWorkspace().GetHeight();
		}
		return super.Init();
	}

	//! TEMPORARY: free (non-slot) Skovmark compositions borrow the vanilla slot camera spots.
	override SCR_EditorImagePositionEntity FindSuitablePosition(array<EEditableEntityLabel> labels)
	{
		if (labels.Contains(EEditableEntityLabel.FACTION_SKV) && labels.Contains(EEditableEntityLabel.ENTITYTYPE_COMPOSITION))
		{
			array<EEditableEntityLabel> withSlot = {};
			withSlot.Copy(labels);
			if (labels.Contains(EEditableEntityLabel.TRAIT_REARMING))
				withSlot.Insert(EEditableEntityLabel.SLOT_FLAT_LARGE);
			else
				withSlot.Insert(EEditableEntityLabel.SLOT_FLAT_MEDIUM);
			return super.FindSuitablePosition(withSlot);
		}
		if (labels.Contains(EEditableEntityLabel.FACTION_SKV) && labels.Contains(EEditableEntityLabel.ROLE_MEDIC))
		{
			array<EEditableEntityLabel> asRifleman = {};
			asRifleman.Copy(labels);
			asRifleman.RemoveItem(EEditableEntityLabel.ROLE_MEDIC);
			asRifleman.Insert(EEditableEntityLabel.ROLE_RIFLEMAN);
			return super.FindSuitablePosition(asRifleman);
		}
		return super.FindSuitablePosition(labels);
	}
}
#endif

#ifdef WORKBENCH
//! TEMPORARY: the camera depth of field is badly out of focus at this resolution; turn it off while capturing.
modded class SCR_EditorImagePositionEntity
{
	override bool ActivatePosition(ResourceName prefab)
	{
		bool result = super.ActivatePosition(prefab);
		CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
		if (cam)
		{
			SCR_PostProcessCameraComponent pp = SCR_PostProcessCameraComponent.Cast(cam.FindComponent(SCR_PostProcessCameraComponent));
			if (pp)
			{
				SCR_CameraPostProcessEffect dof = pp.FindEffect(PostProcessEffectType.DepthOfFieldBokeh);
				if (dof)
					dof.DeleteEffect();
				SCR_CameraPostProcessEffect dof2 = pp.FindEffect(PostProcessEffectType.DepthOfField);
				if (dof2)
					dof2.DeleteEffect();
			}
		}
		return result;
	}

	//! TEMPORARY: vanilla needs every group member to match a labelled sub-position and the group to fit.
	//! For Skovmark groups, members without a match take any free sub-position; members beyond the spots are left out.
	protected int m_iSkvGroupWaits;

	//! TEMPORARY: groups need time for every member to spawn, so give group positions a longer delay before the shot.
	override float GetDelay()
	{
		if (!m_aSubPositions.IsEmpty())
			return Math.Max(super.GetDelay(), 9);
		return super.GetDelay();
	}

	override protected bool ActivateGroupPosition(SCR_AIGroup group, EntitySpawnParams spawnParams)
	{
		if (!group)
			return false;
		array<AIAgent> current = {};
		int have = group.GetAgents(current);
		Print(string.Format("SKV capture wait %1: agents %2, to spawn %3, queue %4, max %5", m_iSkvGroupWaits, have, group.GetNumberOfMembersToSpawn(), group.GetSpawnQueueSize(), group.GetMaxUnitsToSpawn()), LogLevel.NORMAL);
		if ((group.GetSpawnQueueSize() > 0 || have < group.GetNumberOfMembersToSpawn()) && m_iSkvGroupWaits < 12)
		{
			m_iSkvGroupWaits++;
			GetGame().GetCallqueue().CallLater(ActivateGroupPosition, 500, false, group, spawnParams);
			return true;
		}
		m_iSkvGroupWaits = 0;
		array<AIAgent> agents = {};
		int agentCount = group.GetAgents(agents);
		Print(string.Format("SKV capture: group has %1 members, position has %2 sub-positions", agentCount, m_aSubPositions.Count()), LogLevel.NORMAL);

		m_Entity = GetGame().SpawnEntity(GenericEntity, GetWorld(), spawnParams);
		vector transform[4];
		SCR_SortedArray<SCR_EditorImagePositionEntity> subPositions = new SCR_SortedArray<SCR_EditorImagePositionEntity>();
		subPositions.CopyFrom(m_aSubPositions);

		for (int i = 0; i < agentCount; i++)
		{
			if (subPositions.Count() == 0)
				break;

			IEntity member = agents[i].GetControlledEntity();
			SCR_EditableEntityComponent editableMember = SCR_EditableEntityComponent.GetEditableEntity(member);
			SCR_EditableEntityUIInfo info = SCR_EditableEntityUIInfo.Cast(editableMember.GetInfo());
			array<EEditableEntityLabel> memberLabels = {};
			if (info)
				info.GetEntityLabels(memberLabels);

			SCR_EditorImagePositionEntity subPosition = FindSuitableSubPosition(subPositions, memberLabels);
			if (!subPosition)
				subPosition = subPositions.GetValue(subPositions.Count() - 1);

			SCR_EditorImagePositionCharacterPose pose = CurrentPose(member, subPosition);
			if (!pose)
				continue;

			Resource characterResource = BaseContainerTools.CreateContainerFromInstance(member);
			ResourceName weaponIK = CharacterWeaponIK(characterResource, pose);

			subPositions.RemoveValues(subPosition);
			subPosition.GetTransform(transform);
			CloneCharacter(member, transform);
			subPosition.SetPose(member, pose, weaponIK);
			subPosition.EOnImagePositonActivate(member);
		}
		SCR_EntityHelper.DeleteEntityAndChildren(group);

		EOnImagePositonActivate(m_Entity);
		return true;
	}
}
#endif
