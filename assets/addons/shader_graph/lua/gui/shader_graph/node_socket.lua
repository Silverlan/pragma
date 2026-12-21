-- SPDX-FileCopyrightText: (c) 2024 Silverlan <opensource@pragma-engine.com>
-- SPDX-License-Identifier: MIT

local Element = util.register_class("gui.GraphNodeSocket", gui.Base)
Element.SOCKET_TYPE_INPUT = 0
Element.SOCKET_TYPE_OUTPUT = 1
function Element:OnInitialize()
	gui.Base.OnInitialize(self)
	self:AddStyleClass("graph-node-socket")
	self:SetSize(14, 14)
	gui.create("WITexturedRect", self):AddStyleClass("graph-node-socket__ring")
	self.m_dot = gui.create("WITexturedRect", self):AddStyleClass("graph-node-socket__dot")
end
function Element:SetLinked(linked)
	if linked then
		self:AddStyleClass("graph-node-socket--linked")
	else
		self:RemoveStyleClass("graph-node-socket--linked")
	end
	self:RefreshSkin()
end
function Element:SetSocket(node, socket, socketType)
	self.m_node = node
	self.m_socket = socket
	self.m_socketType = socketType
end
function Element:GetNode()
	return self.m_node
end
function Element:GetSocket()
	return self.m_socket
end
function Element:GetSocketType()
	return self.m_socketType
end
gui.register("graph_node_socket", Element)
