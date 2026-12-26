//! Role list of the spawn screen. It shows six roles at a time. In the base game a click on an arrow only moves an unseen marker by
//! one role, so with a long list nothing seems to happen until the sixth click. Here every click turns a whole page, and after the
//! last page the first one follows.
modded class SCR_LoadoutGallery
{
	//------------------------------------------------------------------------------------------------
	override void OnNavigationLeft()
	{
		SKV_TurnPage(-1);
	}

	//------------------------------------------------------------------------------------------------
	override void OnNavigationRight()
	{
		SKV_TurnPage(1);
	}

	//------------------------------------------------------------------------------------------------
	protected int SKV_GetPageCount(int items)
	{
		return (items + m_iCountShownItems - 1) / m_iCountShownItems;
	}

	//------------------------------------------------------------------------------------------------
	protected void SKV_TurnPage(int direction)
	{
		if (!m_wRoot.IsEnabledInHierarchy() || !m_wRoot.IsVisibleInHierarchy())
			return;

		if (m_iCountShownItems < 1 || m_aWidgets.Count() <= m_iCountShownItems)
			return;

		int shown = 0;
		foreach (int i, Widget tile : m_aWidgets)
		{
			if (tile && tile.IsVisible())
			{
				shown = i;
				break;
			}
		}

		int pages = SKV_GetPageCount(m_aWidgets.Count());
		int page = (shown / m_iCountShownItems + direction + pages) % pages;
		SetFocusedItem(page * m_iCountShownItems, true);
	}

	//------------------------------------------------------------------------------------------------
	//! The base game leaves out the dash of a last page that is not full
	override protected void SetupHints(int count, bool animate = true)
	{
		super.SetupHints(count, animate);

		if (!m_Hint || m_iCountShownItems < 1 || count <= m_iCountShownItems || count % m_iCountShownItems == 0)
			return;

		m_Hint.SetItemCount(SKV_GetPageCount(count), animate);
		m_Hint.SetCurrentItem(m_iSelectedItem / m_iCountShownItems);
	}
}
