-- SPDX-FileCopyrightText: (c) 2021 Silverlan <opensource@pragma-engine.com>
-- SPDX-License-Identifier: MIT

include("wibasefileexplorer.lua")

local Element = util.register_class("gui.WIFileExplorer", gui.Base, gui.BaseFileExplorer)
Element.COLUMN_NAME = 1
Element.COLUMN_TYPE = 2
Element.COLUMN_FILE_SIZE = 3
Element.COLUMN_DATE_MODIFIED = 4
Element.COLUMN_COUNT = 5

local names = {
	[Element.COLUMN_NAME] = locale.get_text("name"),
	[Element.COLUMN_TYPE] = locale.get_text("type"),
	[Element.COLUMN_FILE_SIZE] = locale.get_text("file_size"),
	[Element.COLUMN_DATE_MODIFIED] = locale.get_text("date_modified"),
}

local COLUMN_WIDTHS = {
	[Element.COLUMN_TYPE] = 110,
	[Element.COLUMN_FILE_SIZE] = 90,
	[Element.COLUMN_DATE_MODIFIED] = 160,
}

local ICON_BY_EXTENSION = {
	mp4 = "video", webm = "video", mkv = "video", avi = "video",
	txt = "text", md = "text", json = "text", lua = "text", udm = "text",
}

local function get_asset_extensions(type)
	return table.merge(asset.get_supported_extensions(type), asset.get_supported_import_file_extensions(type))
end

for _, ext in ipairs(get_asset_extensions(asset.TYPE_MODEL)) do ICON_BY_EXTENSION[ext] = "model" end
for _, ext in ipairs(get_asset_extensions(asset.TYPE_AUDIO)) do ICON_BY_EXTENSION[ext] = "audio" end
for _, ext in ipairs(get_asset_extensions(asset.TYPE_TEXTURE)) do ICON_BY_EXTENSION[ext] = "image" end
for _, ext in ipairs(get_asset_extensions(asset.TYPE_MATERIAL)) do ICON_BY_EXTENSION[ext] = "image" end

local function create_icon(category)
	local container = gui.create_hbox()
	container:AddStyleClass("file-explorer__icon-container")

	local el = gui.create("WITexturedRect", container)
	el:AddStyleClass("file-explorer__icon")
	el:AddStyleClass("file-explorer__icon--" .. category)
	return container
end

local function set_cell(row, colIdx, colType, text, isHeader)
	local idx = colIdx - 1
	local lbl = row:SetValue(idx, text)
	if not isHeader and colType ~= Element.COLUMN_NAME and util.is_valid(lbl) then
		lbl:AddStyleClass("file-explorer__secondary")
	end
	if colType == Element.COLUMN_FILE_SIZE then
		row:GetCell(idx):AddStyleClass("table-cell--right")
	end
	return lbl
end

function gui.WIFileExplorer:__init()
	gui.Base.__init(self)
	gui.BaseFileExplorer.__init(self)
end

function gui.WIFileExplorer:InvalidateFileList()
	self.m_listDirty = true
	self:ScheduleUpdate()
end
function gui.WIFileExplorer:OnPathChanged(path) self:InvalidateFileList() end

function gui.WIFileExplorer:OnUpdate()
	if self.m_listDirty then self.m_listDirty = false; self:ListFiles() end
end

function gui.WIFileExplorer:FlushFileList()
	if self.m_listDirty then self.m_listDirty = false; self:ListFiles() end
end

function gui.WIFileExplorer:OnInitialize()
	gui.Base.OnInitialize(self)

	self.m_tRowInfo = {}
	local t = gui.create("WITable", self)
	t:SetAlignment(gui.ALIGNMENT_FILL)
	t:SetScrollable(true)
	t:SetSortable(true)
	t:SetSortFunction(function(a, b, colIdx, ascending)
		local adata = self.m_tRowInfo[a]
		local bdata = self.m_tRowInfo[b]
		if adata ~= nil and bdata ~= nil then
			if adata.isDirectory and not bdata.isDirectory then
				return true
			end
			if not adata.isDirectory and bdata.isDirectory then
				return false
			end
		end
		-- ".." should always be first item
		local aIsParent = (a:GetValue(0) == "..")
		local bIsParent = (b:GetValue(0) == "..")
		if aIsParent or bIsParent then
			return aIsParent and not bIsParent
		end

		local valA = a:GetValue(colIdx)
		local valB = b:GetValue(colIdx)
		local colType = self:GetColumnType(colIdx)

		-- Sort by byte size
		if colType == Element.COLUMN_FILE_SIZE and adata ~= nil and bdata ~= nil then
			valA = adata.size or 0
			valB = bdata.size or 0
		end

		if colType ~= Element.COLUMN_NAME and valA == valB then
			-- Fall-back to alphabetical sorting
			local idx = self:GetColumnIndex(Element.COLUMN_NAME)
			if idx ~= nil then
				valA = a:GetValue(idx)
				valB = b:GetValue(idx)
			end
		end
		if ascending then
			return valA < valB
		end
		return valA > valB
	end)
	t:SetSelectableMode(gui.Table.SELECTABLE_MODE_SINGLE)
	self.m_pFileList = t

	self.m_columnStates = {}
	self.m_columIndexToType = {}
	for i = 1, Element.COLUMN_COUNT - 1 do
		self:SetColumnEnabled(i, false)
	end
	self:SetColumnEnabled(Element.COLUMN_NAME, true)
	self:SetColumnEnabled(Element.COLUMN_TYPE, true)
	self:SetColumnEnabled(Element.COLUMN_FILE_SIZE, true)
	self:UpdateColumns()

	self:SetPath("/")
	self:AddStyleClass("file-explorer")
end
function gui.WIFileExplorer:SetColumnEnabled(colType, enabled)
	self.m_columnStates[colType] = {
		enabled = enabled,
	}
end
function gui.WIFileExplorer:IsColumnEnabled(colType)
	return self.m_columnStates[colType].enabled or false
end
function gui.WIFileExplorer:GetColumnType(colIdx)
	return self.m_columIndexToType[colIdx]
end
function gui.WIFileExplorer:GetColumnIndex(colType)
	return self.m_columnStates[colType].columnIndex
end
function gui.WIFileExplorer:SetEnabledColumns(cols)
	local colMap = {}
	for _, col in ipairs(cols) do
		colMap[col] = true
	end
	for i = 1, Element.COLUMN_COUNT - 1 do
		self:SetColumnEnabled(i, colMap[i] or false)
	end
	self:UpdateColumns()
end
function gui.WIFileExplorer:GetEnabledColumns()
	local t = {}
	for i = 1, Element.COLUMN_COUNT - 1 do
		if self:IsColumnEnabled(i) then
			table.insert(t, i)
		end
	end
	return t
end
function gui.WIFileExplorer:UpdateColumns()
	local t = self.m_pFileList
	t:Clear(true)

	self.m_columIndexToType = {}
	for i = 1, Element.COLUMN_COUNT - 1 do
		self.m_columnStates[i].columnIndex = nil
	end
	local row = t:AddHeaderRow()
	for colIdx, colType in ipairs(self:GetEnabledColumns()) do
		set_cell(row, colIdx, colType, names[colType], true)
		if COLUMN_WIDTHS[colType] then
			t:SetColumnWidth(colIdx - 1, COLUMN_WIDTHS[colType])
		end
		self.m_columnStates[colType].columnIndex = colIdx - 1
		self.m_columIndexToType[colIdx - 1] = colType
	end
end
function gui.WIFileExplorer:GetSelectedFile(relativePath)
	relativePath = relativePath or false
	local path
	if relativePath == false then
		path = self:GetAbsolutePath()
	else
		path = self:GetPath()
		if path == "/" then
			path = ""
		end
	end
	local t = self.m_pFileList
	if util.is_valid(t) == true then
		local pRow = t:GetFirstSelectedRow()
		if pRow ~= nil then
			local pCell = pRow:GetCell(0)
			if pCell ~= nil then
				local pText = pCell:GetFirstChild("WIText")
				if pText ~= nil then
					path = path .. pText:GetText()
				end
			end
		end
	end
	if #path > 0 and path:sub(1, 1) == "/" then
		path = path:sub(2, #path)
	end
	return path
end
function gui.WIFileExplorer:GetIcon(row)
	return self.m_tRowInfo[row].icon
end
function gui.WIFileExplorer:ListFiles()
	local t = self.m_pFileList
	if util.is_valid(t) == false then
		return
	end
	t:Clear()
	self.m_tRowInfo = {}

	local tFiles, tDirectories = self:FindFiles()
	local cols = self:GetEnabledColumns()
	local path = self:GetPath()
	local rootPath = self:GetRootPath()
	for _, dirName in ipairs(tDirectories) do
		local pIcon = create_icon("folder")

		local fPath = dirName
		if path ~= "/" then
			fPath = rootPath .. path .. fPath
		else
			fPath = rootPath
		end

		local row = t:AddRow()
		row:InsertElement(0, pIcon)
		for colIdx, colType in ipairs(cols) do
			if colType == Element.COLUMN_NAME then
				set_cell(row, colIdx, colType, dirName)
			elseif colType == Element.COLUMN_TYPE then
				set_cell(row, colIdx, colType, locale.get_text("file_folder"))
			elseif colType == Element.COLUMN_FILE_SIZE then
				set_cell(row, colIdx, colType, "")
			elseif colType == Element.COLUMN_DATE_MODIFIED then
				set_cell(row, colIdx, colType, file.get_last_write_time(fPath) or "")
			end
		end
		row:GetCell(0):SetTooltip(path .. fPath)
		row:AddCallback("OnDoubleClick", function(pRow)
			if util.is_valid(self) == false then
				return
			end
			self:SetPath(self:GetPath() .. dirName)
		end)
		self.m_tRowInfo[row] = {
			isDirectory = true,
			icon = pIcon,
		}
		self:CallCallbacks("OnDirectoryRowAdded", row, fPath)
	end
	if self.m_isDirExplorer ~= true then
		for _, fName in ipairs(tFiles) do
			local fPath = fName
			if path ~= "/" then
				fPath = rootPath .. path .. fPath
			else
				fPath = rootPath
			end
			local sz = file.get_size(fPath)
			local ext = file.get_file_extension(fPath)
			local fileType = (ext ~= nil) and ext:upper() or locale.get_text("unknown")
			local pIcon = create_icon(ICON_BY_EXTENSION[(ext or ""):lower()] or "file")

			local row = t:AddRow()
			row:InsertElement(0, pIcon)
			for colIdx, colType in ipairs(cols) do
				if colType == Element.COLUMN_NAME then
					set_cell(row, colIdx, colType, fName)
				elseif colType == Element.COLUMN_TYPE then
					set_cell(row, colIdx, colType, fileType)
				elseif colType == Element.COLUMN_FILE_SIZE then
					set_cell(row, colIdx, colType, util.get_pretty_bytes(sz))
				elseif colType == Element.COLUMN_DATE_MODIFIED then
					set_cell(row, colIdx, colType, file.get_last_write_time(fPath) or "")
				end
			end
			row:GetCell(0):SetTooltip(path .. fPath)
			row:AddCallback("OnMouseEvent", function(pRow, button, action, mods)
				if util.is_valid(self) == false then
					return
				end
				if button == input.MOUSE_BUTTON_LEFT and action == input.STATE_PRESS then
					if self:CallCallbacks("OnFileClicked", fName) == util.EVENT_REPLY_HANDLED then
						return
					end
				end
				self:CallCallbacks("OnFileMouseEvent", pRow, path .. fPath, button, action, mods)
			end)
			row:AddCallback("OnDoubleClick", function(pRow)
				if util.is_valid(self) == false then
					return
				end
				self:CallCallbacks("OnFileSelected", fPath)
			end)
			self.m_tRowInfo[row] = {
				isDirectory = false,
				icon = pIcon,
				size = sz,
			}
			self:CallCallbacks("OnFileRowAdded", row, fPath)
		end
	end
	t:Sort()

	local numEntries = #tFiles + #tDirectories
	if #tDirectories > 0 and tDirectories[1] == ".." then
		numEntries = numEntries - 1
	end
	if util.is_valid(self.m_emptyLabel) == false then
		local lbl = gui.create("WIText", self)
		lbl:AddStyleClass("file-explorer__empty")
		lbl:SetText(locale.get_text("file_explorer_empty"))
		lbl:SizeToContents()
		self.m_emptyLabel = lbl
	end
	self.m_emptyLabel:SetVisible(numEntries == 0)
end
gui.register("file_explorer", gui.WIFileExplorer)
