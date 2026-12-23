-- SPDX-FileCopyrightText: (c) 2021 Silverlan <opensource@pragma-engine.com>
-- SPDX-License-Identifier: MIT

local TabbedPanelTab = util.register_class("gui.TabbedPanelTab", gui.Base)
function TabbedPanelTab:OnInitialize()
	gui.Base.OnInitialize(self)
	self:AddStyleClass("tabbed-panel__tab")
	self:SetAutoSizeToContents(true, true)
	self:SetMouseInputEnabled(true)
	self.m_bSelected = false

	local content = gui.create_hbox(self):AddStyleClass("tabbed-panel__tab-content")
	self.m_pText = gui.create("WIText", content):AddStyleClass("tabbed-panel__tab-title")

	self:AddCallback("OnMousePressed", function()
		self:SetSelected(true)
	end)
end
function TabbedPanelTab:SetSelected(b)
	if b == self.m_bSelected then
		return
	end
	self.m_bSelected = b
	if b then
		self:AddStyleClass("tabbed-panel__tab--selected")
	else
		self:RemoveStyleClass("tabbed-panel__tab--selected")
	end
	self:RefreshSkin()
	self:CallCallbacks("OnSelected", b)
end
function TabbedPanelTab:IsSelected() return self.m_bSelected end
function TabbedPanelTab:SetTitle(title)
	if util.is_valid(self.m_pText) then
		self.m_pText:SetText(title)
	end
end
function TabbedPanelTab:GetTitle()
	return util.is_valid(self.m_pText) and self.m_pText:GetText() or ""
end
gui.register("tabbed_panel_tab", TabbedPanelTab)

---------------

local TabbedPanel = util.register_class("gui.TabbedPanel", gui.Base)
function TabbedPanel:OnInitialize()
	gui.Base.OnInitialize(self)
	self:AddStyleClass("tabbed-panel")
	self.m_tTabs = {}
	self.m_tabIdentifierToTab = {}

	local content = gui.create_vbox(self):AddStyleClass("tabbed-panel__content-area")

	local scroll = gui.create("WIScrollContainer", content):AddStyleClass("tabbed-panel__tab-bar")
	self.m_tabScroll = scroll
	self.m_tabBar = gui.create_hbox(scroll):AddStyleClass("tabbed-panel__tab-strip")

	self.m_panelArea = gui.create("WIBase", content):AddStyleClass("tabbed-panel__panels")
end
function TabbedPanel:FindTab(name) return self.m_tabIdentifierToTab[name] end
function TabbedPanel:AddTab(name)
	local tab = gui.create("tabbed_panel_tab", self.m_tabBar)
	tab:SetTitle(name)

	local panel = gui.create("WIBase", self.m_panelArea):AddStyleClass("tabbed-panel__panel")
	panel:SetAlignment(gui.ALIGNMENT_FILL)
	panel:SetVisible(false)

	table.insert(self.m_tTabs, { tab = tab, panel = panel })
	self.m_tabIdentifierToTab[name] = tab

	tab:AddCallback("OnSelected", function(tab, selected)
		if selected == false or self:IsValid() == false then
			return
		end
		local selectedPanel
		for _, data in ipairs(self.m_tTabs) do
			local isSelected = (data.tab == tab)
			data.panel:SetVisible(isSelected)
			if isSelected then
				selectedPanel = data.panel
			else
				data.tab:SetSelected(false)
			end
		end
		self:CallCallbacks("OnTabSelected", tab, selectedPanel)
	end)
	self:ScheduleUpdate()
	return panel
end
function TabbedPanel:OnUpdate()
	for _, data in ipairs(self.m_tTabs) do
		if data.tab:IsSelected() then
			return
		end
	end
	if #self.m_tTabs > 0 then
		self.m_tTabs[1].tab:SetSelected(true)
	end
end
gui.register("tabbed_panel", TabbedPanel)
