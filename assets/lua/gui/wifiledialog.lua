-- SPDX-FileCopyrightText: (c) 2021 Silverlan <opensource@pragma-engine.com>
-- SPDX-License-Identifier: MIT

include("/gui/wifileexplorer.lua")
include("/gui/dialog.lua")

util.register_class("gui.WIFileDialog", gui.Base)

gui.WIFileDialog.TYPE_OPEN = 0
gui.WIFileDialog.TYPE_SAVE = 1

gui.WIFileDialog.TITLE_BAR_HEIGHT = 24

function gui.WIFileDialog:OnInitialize()
	gui.Base.OnInitialize(self)
	self:AddStyleClass("file-dialog")

	local content = gui.create_vbox(self)
	content:AddStyleClass("file-dialog__content-area")
	self.m_pContent = content

	local titleBar = gui.create_hbox(content)
	titleBar:AddStyleClass("file-dialog__title-bar")
	self.m_pTitle = gui.create("WIText", titleBar)

	local body = gui.create_vbox(content)
	body:AddStyleClass("file-dialog__body")

	local pPath = gui.create("WIText", body)
	pPath:AddStyleClass("file-dialog__path")
	self.m_pPath = pPath

	local t = gui.create("file_explorer", body)
	t:AddStyleClass("file-dialog__explorer")
	t:AddCallback("OnPathChanged", function(p, path)
		if util.is_valid(self) == false or util.is_valid(self.m_pPath) == false then
			return
		end
		self.m_pPath:SetText(path)
		self:CallCallbacks("OnPathChanged", path)
	end)
	t:AddCallback("OnFileClicked", function(p, fName)
		if util.is_valid(self) == false then
			return
		end
		self:SetFileName(fName)
		self:CallCallbacks("OnFileClicked", fName)
	end)
	t:AddCallback("OnFileSelected", function(p, fPath)
		if util.is_valid(self) == false then
			return
		end
		self:CallCallbacks("OnFileSelected", fPath)
		self:Close()
	end)
	t:SetColumnEnabled(gui.WIFileExplorer.COLUMN_DATE_MODIFIED, true)
	t:UpdateColumns()
	self.m_pFileList = t

	local options = gui.create("pfm_controls_menu", body)
	options:AddStyleClass("file-dialog__options")
	self.m_pOptions = options

	local footer = gui.create_hbox(body)
	footer:AddStyleClass("file-dialog__footer")

	local pLbFileName = gui.create("WIText", footer)
	pLbFileName:SetText(locale.get_text("file_name") .. ":")
	self.m_pLbFileName = pLbFileName

	local pFileName = gui.create("WITextEntry", footer)
	pFileName:SetName("filename")
	pFileName:AddStyleClass("file-dialog__file-name")
	pFileName:AddCallback("OnTextEntered", function() self:Accept() end)
	self.m_pFileName = pFileName

	local pButtonOpen = gui.create("wibutton", footer)
	pButtonOpen:SetName("apply")
	pButtonOpen:AddStyleClass("file-dialog__button")
	pButtonOpen:AddCallback("OnPressed", function(pButton) self:Accept() end)
	self.m_pButtonOpen = pButtonOpen

	local pButtonCancel = gui.create("wibutton", footer)
	pButtonCancel:SetName("cancel")
	pButtonCancel:AddStyleClass("file-dialog__button")
	pButtonCancel:SetText(locale.get_text("cancel"))
	pButtonCancel:AddCallback("OnPressed", function(pButton) self:Close() end)
	self.m_pButtonCancel = pButtonCancel

	self:SetType(gui.WIFileDialog.TYPE_OPEN)
	self:SetSize(640, 440)
end

function gui.WIFileDialog:Accept()
	self:CallCallbacks("OnFileSelected", self:GetFilePath(false))
	self:Close()
end

function gui.WIFileDialog:SetType(type)
	self.m_type = type
	local text = locale.get_text((type == gui.WIFileDialog.TYPE_OPEN) and "open" or "save")
	if util.is_valid(self.m_pButtonOpen) == true then
		self.m_pButtonOpen:SetText(text)
	end
	if util.is_valid(self.m_pTitle) == true then
		self.m_pTitle:SetText(text)
	end
end

function gui.WIFileDialog:MakeDirectoryExplorer()
	if util.is_valid(self.m_pFileList) == true then
		self.m_pFileList:MakeDirectoryExplorer()
	end
end
function gui.WIFileDialog:IsInRootDirectory()
	if util.is_valid(self.m_pFileList) == true then
		return self.m_pFileList:IsInRootDirectory()
	else
		return false
	end
end
function gui.WIFileDialog:SetPath(path)
	if util.is_valid(self.m_pFileList) == true then
		self.m_pFileList:SetPath(path)
	end
end
function gui.WIFileDialog:SetRootPath(path)
	if util.is_valid(self.m_pFileList) == true then
		self.m_pFileList:SetRootPath(path)
	end
end
function gui.WIFileDialog:SetExtensions(exts)
	if util.is_valid(self.m_pFileList) == true then
		self.m_pFileList:SetExtensions(exts)
	end
end
function gui.WIFileDialog:GetRootPath()
	if util.is_valid(self.m_pFileList) == true then
		return self.m_pFileList:GetRootPath()
	else
		return ""
	end
end
function gui.WIFileDialog:GetPath()
	if util.is_valid(self.m_pFileList) == true then
		return self.m_pFileList:GetPath()
	else
		return ""
	end
end
function gui.WIFileDialog:GetAbsolutePath()
	if util.is_valid(self.m_pFileList) == true then
		return self.m_pFileList:GetAbsolutePath()
	else
		return ""
	end
end
function gui.WIFileDialog:GetSelectedFile(relativePath)
	if util.is_valid(self.m_pFileList) == true then
		return self.m_pFileList:GetSelectedFile(relativePath)
	else
		return ""
	end
end

function gui.WIFileDialog:SetFileName(fileName)
	if util.is_valid(self.m_pFileName) == false then
		return
	end
	self.m_pFileName:SetText(fileName)
end
function gui.WIFileDialog:GetFileList()
	return self.m_pFileList
end
function gui.WIFileDialog:MakePathRelative(path)
	local p = util.Path.CreateFilePath(path)
	p:MakeRelative(self:GetRootPath())
	return p:GetString()
end
function gui.WIFileDialog:MakePathAbsolute(path)
	return util.Path.CreatePath(self:GetRootPath()):GetString() .. path
end
function gui.WIFileDialog:GetFilePath(relativePath)
	if util.is_valid(self.m_pFileList) == false then
		return ""
	end
	local path = relativePath and self.m_pFileList:GetPath() or self.m_pFileList:GetAbsolutePath()
	if util.is_valid(self.m_pFileName) == false then
		return ""
	end
	return util.FilePath(path, self.m_pFileName:GetText()):GetString()
end
function gui.WIFileDialog:GetType()
	return self.m_type
end
function gui.WIFileDialog:Close()
	gui.close_dialog()
end
function gui.WIFileDialog:GetOptionsPanel()
	return self.m_pOptions
end
gui.register("file_dialog", gui.WIFileDialog)

gui.create_file_open_dialog = function(fcOnFileSelected, parent)
	local dialog, frame, fileDialog = gui.create_dialog(function()
		local el = gui.create("file_dialog")
		el:SetName("file_dialog")
		el:SetType(gui.WIFileDialog.TYPE_OPEN)
		if fcOnFileSelected ~= nil then
			el:AddCallback("OnFileSelected", fcOnFileSelected)
		end
		return el
	end, parent)
	frame:GetDragArea():SetHeight(gui.WIFileDialog.TITLE_BAR_HEIGHT)
	return fileDialog
end
gui.create_file_save_dialog = function(fcOnFileSelected, parent)
	local dialog, frame, fileDialog = gui.create_dialog(function()
		local el = gui.create("file_dialog")
		el:SetName("file_dialog")
		el:SetType(gui.WIFileDialog.TYPE_SAVE)
		if fcOnFileSelected ~= nil then
			el:AddCallback("OnFileSelected", fcOnFileSelected)
		end
		return el
	end, parent)
	frame:GetDragArea():SetHeight(gui.WIFileDialog.TITLE_BAR_HEIGHT)
	return fileDialog
end
