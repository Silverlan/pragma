-- SPDX-FileCopyrightText: (c) 2021 Silverlan <opensource@pragma-engine.com>
-- SPDX-License-Identifier: MIT

gui.impl = gui.impl or {}
gui.close_dialog = function()
	if gui.impl.activeDialog == nil or util.is_valid(gui.impl.activeDialog) == false then
		return
	end
	gui.impl.activeDialog:RemoveSafely()
	gui.impl.activeDialog = nil
end
gui.DIALOG_RESULT_OK = 0
gui.DIALOG_RESULT_CANCELLED = 1
gui.DIALOG_RESULT_NO_SELECTION = 2
gui.create_dialog = function(fCreateElement, parent, noFrame, minSize, maxSize)
	gui.close_dialog()

	local pDialog = gui.create("WIRect", parent)
	pDialog:SetColor(Color(0, 0, 0, 220))
	pDialog:SetAlignment(gui.ALIGNMENT_FILL)
	pDialog:Update()
	gui.impl.activeDialog = pDialog

	if noFrame then
		local el = fCreateElement()
		el:SetParent(pDialog)
		return pDialog, nil, el
	end

	local frame = gui.create("WITransformable", pDialog)
	frame:SetDraggable(true)
	frame:SetResizable(true)
	frame:SetMinSize(minSize or Vector2i(300, 200))
	frame:SetMaxSize(maxSize or Vector2i(800, 512))
	frame:SetSize(512, 256)
	frame:SetZPos(200000)

	frame:SetAlignment(gui.ALIGNMENT_FILL)

	local pDrag = frame:GetDragArea()
	pDrag:SetHeight(31)
	pDrag:SetHorizontalAlignment(gui.ALIGNMENT_FILL)

	local el = fCreateElement()
	el:SetParent(frame)
	frame:SetSize(el:GetSize())
	el:SetAlignment(gui.ALIGNMENT_FILL)

	local pMainOutline = gui.create("WIOutlinedRect", frame)
	pMainOutline:SetAlignment(gui.ALIGNMENT_FILL)
	pMainOutline:AddStyleClass("outline")

	frame:CenterToParent()
	frame:TrapFocus(true)
	frame:RequestFocus()

	return pDialog, frame, el
end
