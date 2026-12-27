// SPDX-FileCopyrightText: (c) 2019 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

module;

#include "pragma/console/helper.hpp"

module pragma.client;

import :console.commands;

namespace pragma::debug {
	std::string get_element_info(pragma::gui::types::WIBase &el)
	{
		std::stringstream ss;
		auto pos = el.GetAbsolutePos();
		auto size = el.GetSize();

		ss << "Class: " << el.GetClass() << "\nName: " << el.GetName() << "\nIndex: " << el.GetIndex() << "\nSize: (" << size.x << "," << size.y << ")"
		   << "\nPos: (" << pos.x << "," << pos.y << ")";

		if(el.HasAnchor()) {
			float left, top, right, bottom;
			if(el.GetAnchor(left, top, right, bottom)) {
				ss << "\nAnchor: (" << left << "," << top << "," << right << "," << bottom << ")";
				ss << "\nAnchor Edges: ";
				auto addPipe = false;
				constexpr auto n = math::to_integral(gui::Anchor::Edge::Count);
				for(auto i = 0; i < n; ++i) {
					auto edge = static_cast<gui::Anchor::Edge>(i);
					if(!el.IsAnchorEdgeEnabled(edge))
						continue;
					if(addPipe) {
						ss << " | ";
						addPipe = false;
					}
					ss << magic_enum::enum_name(edge);
					addPipe = true;
				}
			}
		}

		if(auto &styleClasses = el.GetStyleClasses(); !styleClasses.empty()) {
			std::vector<std::string> strings;
			strings.reserve(styleClasses.size());
			for(auto &styleClass : styleClasses)
				strings.push_back(std::string {styleClass});
			ss << "\nStyle Classes: " << string::implode(strings);
		}
		auto debugInfo = el.GetDebugInfo();
		if(debugInfo.empty() == false)
			ss << "\nDebug Info: " << debugInfo;
		return ss.str();
	}

	gui::types::WIBase *find_gui_element(std::vector<std::string> &argv)
	{
		if(argv.empty())
			return nullptr;
		auto &elName = argv.front();
		gui::types::WIBase *el = nullptr;
		el = gui::WGUI::GetInstance().FindByFilter([&elName](gui::types::WIBase &el) -> bool { return string::compare(el.GetName(), elName, false); });
		if(!el && util::is_integer(elName))
			el = gui::WGUI::GetInstance().FindByIndex(util::to_int(elName));
		if(!el) {
			Con::CWAR << "Unable to find element by name or index '" << elName << "'!" << Con::endl;
			return nullptr;
		}
		return el;
	}
}

class GUIDebugCursorManager {
  public:
	GUIDebugCursorManager();
	~GUIDebugCursorManager();
	bool Initialize();
	void SetTargetGUIElementOverride(pragma::gui::types::WIBase *el);
  private:
	static std::string GetElementInfo(pragma::gui::types::WIBase &el);
	void Clear();
	void OnThink();
	bool ShouldPass(pragma::gui::types::WIBase &el) const;
	void SetTargetGUIElement(pragma::gui::types::WIBase *optEl, bool clear);
	void SetWindow(prosper::Window &window);

	void SelectNextParentInHierarchy();
	void SelectNextChildInHierarchy();

	CallbackHandle m_cbThink = {};
	CallbackHandle m_cbScroll = {};
	CallbackHandle m_cbMiddleMouse = {};
	CallbackHandle m_cbOnClose = {};
	std::weak_ptr<prosper::Window> m_curWindow {};
	pragma::gui::WIHandle m_hText = {};
	pragma::gui::WIHandle m_targetElementOverride;
	std::array<pragma::gui::WIHandle, 4> m_borderElements = {};
	std::array<pragma::gui::WIHandle, 4> m_borderElementsConstrained = {};
	std::vector<pragma::gui::WIHandle> m_cursorElementList = {}; // Last element is bottom-most element in hierarchy, all elements above are parents
	std::unordered_set<pragma::gui::types::WIBase *> m_ignoreList;
};

GUIDebugCursorManager::GUIDebugCursorManager()
{
	// Disable hover effects to make inspecting easier
	pragma::gui::WGUI::GetInstance().SetHoverCheckEnabled(false);
	pragma::gui::WGUI::GetInstance().SetCursorMoveCheckEnabled(false);
}

GUIDebugCursorManager::~GUIDebugCursorManager()
{
	pragma::gui::WGUI::GetInstance().SetHoverCheckEnabled(true);
	pragma::gui::WGUI::GetInstance().SetCursorMoveCheckEnabled(true);
	Clear();
}

void GUIDebugCursorManager::Clear()
{
	if(m_cbThink.IsValid())
		m_cbThink.Remove();
	if(m_cbScroll.IsValid())
		m_cbScroll.Remove();
	if(m_cbMiddleMouse.IsValid())
		m_cbMiddleMouse.Remove();
	if(m_cbOnClose.IsValid())
		m_cbOnClose.Remove();
	if(m_hText.IsValid())
		m_hText->Remove();
	for(auto &hEl : m_borderElements) {
		if(hEl.IsValid())
			hEl->Remove();
	}
	for(auto &hEl : m_borderElementsConstrained) {
		if(hEl.IsValid())
			hEl->Remove();
	}
}

bool GUIDebugCursorManager::Initialize()
{
	auto &gui = pragma::gui::WGUI::GetInstance();
	auto *pText = gui.Create<pragma::gui::types::WIText>();
	if(pText == nullptr)
		return false;
	m_hText = pText->GetHandle();
	pText->SetZPos(std::numeric_limits<int32_t>::max());
	pText->SetVisible(false);
	pText->EnableShadow(true);
	pText->SetColor(colors::Orange);

	for(auto &hEl : m_borderElements) {
		auto *el = pragma::gui::WGUI::GetInstance().Create<pragma::gui::types::WIRect>();
		el->SetColor(colors::Red);
		el->SetZPos(std::numeric_limits<int>::max());
		el->SetVisible(false);
		hEl = el->GetHandle();
	}
	for(auto &hEl : m_borderElementsConstrained) {
		auto *el = pragma::gui::WGUI::GetInstance().Create<pragma::gui::types::WIRect>();
		el->SetColor(colors::Aqua);
		el->SetAlpha(0.75f);
		el->SetZPos(std::numeric_limits<int>::max());
		el->SetVisible(false);
		hEl = el->GetHandle();
	}

	m_cbScroll = pragma::get_cengine()->AddCallback("OnScrollInput", FunctionCallback<bool, std::reference_wrapper<prosper::Window>, Vector2>::CreateWithOptionalReturn([this](bool *reply, std::reference_wrapper<prosper::Window> window, Vector2 scrollAmount) -> CallbackReturnType {
		if(scrollAmount.y == 0.f)
			return CallbackReturnType::NoReturnValue;
		*reply = true;
		if(scrollAmount.y < 0.f)
			SelectNextParentInHierarchy();
		else
			SelectNextChildInHierarchy();
		return CallbackReturnType::HasReturnValue;
	}));
	m_cbMiddleMouse = pragma::get_cengine()->AddCallback("OnMouseInput",
	  FunctionCallback<bool, std::reference_wrapper<prosper::Window>, pragma::platform::MouseButton, pragma::platform::KeyState, pragma::platform::Modifier>::CreateWithOptionalReturn(
	    [this](bool *reply, std::reference_wrapper<prosper::Window> window, pragma::platform::MouseButton button, pragma::platform::KeyState state, pragma::platform::Modifier mods) -> CallbackReturnType {
		    if(button == pragma::platform::MouseButton::Middle || button == pragma::platform::MouseButton::Right) {
			    *reply = true;
			    if(state == pragma::platform::KeyState::Press && !m_cursorElementList.empty()) {
				    auto &hEl = m_cursorElementList.front();
				    if(hEl.IsValid()) {
					    auto *el = hEl.get();
					    std::stringstream ss;
					    el->Print(ss);
					    if(button == pragma::platform::MouseButton::Right) {
						    auto it = m_ignoreList.find(el);
						    if(it == m_ignoreList.end()) {
							    Con::COUT << "Add element '" << ss.str() << "' to ignore list!" << Con::endl;
							    m_ignoreList.insert(el);
						    }
						    else {
							    Con::COUT << "Remove element '" << ss.str() << "' from ignore list!" << Con::endl;
							    m_ignoreList.erase(it);
						    }
					    }
					    else {
						    auto *cl = pragma::get_cengine()->GetClientState();
						    auto *game = cl ? cl->GetGameState() : nullptr;
						    if(game) {
							    auto *l = game->GetLuaState();
							    luabind::object g = luabind::globals(l);
							    // Assign UI element to global variable x
							    g["x"] = pragma::gui::WGUILuaInterface::GetLuaObject(l, *el);
							    Con::COUT << "Assigned element '" << ss.str() << "' to global variable 'x'!" << Con::endl;
							    if(m_hText.IsValid()) {
								    // Flash color
								    m_hText->SetColor(colors::Green);
								    auto hText = m_hText;
								    auto timer = game->CreateTimer(0.25f, 0, FunctionCallback<void>::Create([hText]() mutable {
									    if(!hText.IsValid())
										    return;
									    hText->SetColor(colors::Orange);
								    }),
								      TimerType::RealTime);
								    timer->Start(game);
							    }
						    }
					    }
				    }
			    }
			    return CallbackReturnType::HasReturnValue;
		    }
		    return CallbackReturnType::NoReturnValue;
	    }));
	auto *client = pragma::get_client_state();
	m_cbOnClose = client->AddCallback("OnClose", FunctionCallback<void>::Create([this]() { Clear(); }));
	m_cbThink = client->AddCallback("Think", FunctionCallback<void>::Create([this]() { OnThink(); }));
	return true;
}

bool GUIDebugCursorManager::ShouldPass(pragma::gui::types::WIBase &el) const
{
	if(el.IsVisible() == false || &el == m_hText.get() || el.IsDescendantOf(const_cast<pragma::gui::types::WIBase *>(m_hText.get())))
		return false;
	if(m_ignoreList.find(&el) != m_ignoreList.end())
		return false;
	for(auto &hEl : m_borderElements) {
		if(&el == hEl.get())
			return false;
	}
	for(auto &hEl : m_borderElementsConstrained) {
		if(&el == hEl.get())
			return false;
	}
	return true;
}

void GUIDebugCursorManager::SetWindow(prosper::Window &window)
{
	auto pwindow = window.shared_from_this();
	if(m_curWindow.lock() == pwindow)
		return;
	m_curWindow = pwindow;
	auto *elBase = pragma::gui::WGUI::GetInstance().GetBaseElement(&window);
	if(!elBase)
		return;
	if(m_hText.IsValid())
		m_hText->SetParent(elBase);
	for(auto &hEl : m_borderElements) {
		if(!hEl.IsValid())
			continue;
		hEl->SetParent(elBase);
	}
	for(auto &hEl : m_borderElementsConstrained) {
		if(!hEl.IsValid())
			continue;
		hEl->SetParent(elBase);
	}
	m_cursorElementList.clear();
}

std::string GUIDebugCursorManager::GetElementInfo(pragma::gui::types::WIBase &el) { return pragma::debug::get_element_info(el); }

void GUIDebugCursorManager::SelectNextParentInHierarchy()
{
	if(m_cursorElementList.empty() || m_cursorElementList.front().IsValid() == false)
		return;
	auto &hEl = m_cursorElementList.front();
	auto *parent = hEl->GetParent();
	if(parent)
		SetTargetGUIElement(parent, false);
}
void GUIDebugCursorManager::SelectNextChildInHierarchy()
{
	auto isFirstElement = true;
	for(auto it = m_cursorElementList.begin(); it != m_cursorElementList.end();) {
		auto first = isFirstElement;
		isFirstElement = false;
		auto &hEl = *it;
		if(hEl.IsValid() == false || first) {
			it = m_cursorElementList.erase(it);
			continue;
		}
		auto *el = it->get();
		m_cursorElementList.erase(it);
		SetTargetGUIElement(el, false);
		break;
	}
}

void GUIDebugCursorManager::SetTargetGUIElementOverride(pragma::gui::types::WIBase *el)
{
	m_targetElementOverride = el ? el->GetHandle() : pragma::gui::WIHandle {};
	SetTargetGUIElement(el, true);
}

void GUIDebugCursorManager::SetTargetGUIElement(pragma::gui::types::WIBase *optEl, bool clear)
{
	auto dbgGUIVisible = (optEl != nullptr);
	if(m_hText.IsValid())
		m_hText->SetVisible(dbgGUIVisible);
	for(auto &hEl : m_borderElements) {
		if(hEl.IsValid())
			hEl->SetVisible(dbgGUIVisible);
	}
	for(auto &hEl : m_borderElementsConstrained) {
		if(hEl.IsValid())
			hEl->SetVisible(dbgGUIVisible);
	}

	if(optEl == nullptr) {
		m_cursorElementList.clear();
		return;
	}
	auto &el = *optEl;
	if(m_cursorElementList.empty() == false && m_cursorElementList.back().get() == &el)
		return;
	if(clear)
		m_cursorElementList.clear();
	m_cursorElementList.insert(m_cursorElementList.begin(), el.GetHandle());

	auto *pText = static_cast<pragma::gui::types::WIText *>(m_hText.get());
	if(pText) {
		pText->SetText(GetElementInfo(el));
		Con::COUT << pText->GetText().cpp_str() << Con::endl;
	}

	auto *game = pragma::get_cgame();
	auto *l = game ? game->GetLuaState() : nullptr;
	if(l) {
		// Assign element to global 'debug_ui_element' Lua variable
		auto o = pragma::gui::WGUILuaInterface::GetLuaObject(l, el);
		if(o)
			luabind::globals(l)["debug_ui_element"] = o;
		else
#ifdef WINDOWS_CLANG_COMPILER_FIX
			luabind::globals(l)["debug_ui_element"] = luabind::object {};
#else
			luabind::globals(l)["debug_ui_element"] = Lua::nil;
#endif
	}

	// Initialize border to highlight the element
	auto pos = el.GetAbsolutePos();
	auto size = el.GetSize();
	auto constrainedEndPos = pos + Vector2 {size};
	auto *parent = el.GetParent();
	while(parent) {
		auto endPos = parent->GetAbsolutePos() + Vector2 {parent->GetSize()};
		constrainedEndPos.x = pragma::math::min(constrainedEndPos.x, endPos.x);
		constrainedEndPos.y = pragma::math::min(constrainedEndPos.y, endPos.y);

		parent = parent->GetParent();
	}
	auto constrainedSize = constrainedEndPos - pos;
	constrainedSize.x = pragma::math::max(constrainedSize.x, 0.f);
	constrainedSize.y = pragma::math::max(constrainedSize.y, 0.f);

	auto fInitBorder = [](std::array<pragma::gui::WIHandle, 4> &elements, const Vector2i &pos, const Vector2i &size) {
		auto *top = elements.at(0).get();
		auto *right = elements.at(1).get();
		auto *bottom = elements.at(2).get();
		auto *left = elements.at(3).get();
		if(top) {
			top->SetPos(pos.x - 1, pos.y - 1);
			top->SetSize(size.x + 2, 1);
		}

		if(right) {
			right->SetPos(pos.x + size.x, pos.y - 1);
			right->SetSize(1, size.y + 2);
		}

		if(bottom) {
			bottom->SetPos(pos.x - 1, pos.y + size.y);
			bottom->SetSize(size.x + 2, 1);
		}

		if(left) {
			left->SetPos(pos.x - 1, pos.y - 1);
			left->SetSize(1, size.y + 2);
		}
	};
	fInitBorder(m_borderElements, pos, size);
	fInitBorder(m_borderElementsConstrained, pos, constrainedSize);

	std::string t = "\t";
	auto *pParent = el.GetParent();
	while(pParent != nullptr) {
		// Con::COUT << t << GetElementInfo(*pParent) << Con::endl;
		pParent = pParent->GetParent();
		t += "\t";
	}
	if(pText)
		pText->SizeToContents();
}

void GUIDebugCursorManager::OnThink()
{
	if(m_hText.IsValid() == false)
		return;
	auto &gui = pragma::gui::WGUI::GetInstance();
	auto *window = gui.FindWindowUnderCursor();
	if(window)
		SetWindow(*window);
	auto *pEl = gui.GetCursorGUIElement(nullptr, [this](pragma::gui::types::WIBase *pEl) -> bool { return ShouldPass(*pEl); }, window);
	if(!m_targetElementOverride.IsValid())
		SetTargetGUIElement(pEl, true);

	if(m_hText.IsValid()) {
		auto *pText = static_cast<pragma::gui::types::WIText *>(m_hText.get());
		int32_t x, y;
		gui.GetMousePos(x, y, window);
		auto *parent = pText->GetParent();
		if(parent) {
			auto sz = parent->GetSize();
			if(x + pText->GetWidth() > sz.x)
				x = sz.x - pText->GetWidth();
			if(y + pText->GetHeight() > sz.y)
				y = sz.y - pText->GetHeight();
		}
		pText->SetPos(x, y);
	}
}

static void debug_gui_cursor(pragma::NetworkState *state, pragma::BasePlayerComponent *pl, std::vector<std::string> &argv)
{
	static std::unique_ptr<GUIDebugCursorManager> s_dbgManager = nullptr;
	if(s_dbgManager != nullptr && argv.empty()) {
		s_dbgManager = nullptr;
		return;
	}
	if(!s_dbgManager) {
		s_dbgManager = std::make_unique<GUIDebugCursorManager>();
		if(s_dbgManager->Initialize() == false)
			s_dbgManager = nullptr;
	}
	auto *el = pragma::debug::find_gui_element(argv);
	if(el)
		s_dbgManager->SetTargetGUIElementOverride(el);
}
namespace {
	auto UVN = pragma::console::client::register_command("debug_gui_cursor", &debug_gui_cursor, pragma::console::ConVarFlags::None, "Prints information about the GUI element currently hovered over by the cursor.");
}

static void debug_dump_font_glyph_map(pragma::NetworkState *state, pragma::BasePlayerComponent *pl, std::vector<std::string> &argv)
{
	auto &wgui = pragma::gui::WGUI::GetInstance();
	if(argv.empty()) {
		Con::CWAR << "No font specified!" << Con::endl;
		return;
	}
	auto &fontName = argv.front();
	auto font = pragma::gui::FontManager::GetFont(fontName);
	if(font == nullptr) {
		Con::CWAR << "No font by name '" << fontName << "' found!" << Con::endl;
		return;
	}
	auto glyphMap = font->GetGlyphMap();
	if(glyphMap == nullptr) {
		Con::CWAR << "Font '" << fontName << "' has invalid glyph map!" << Con::endl;
		return;
	}
	auto &glyphImg = glyphMap->GetImage();
	std::string fileName = "temp/font_" + fontName + "_glyph_map";

	pragma::image::TextureInfo texInfo {};
	texInfo.containerFormat = pragma::image::TextureInfo::ContainerFormat::DDS;
	if(!prosper::util::save_texture(fileName, glyphImg, texInfo)) {
		Con::CWAR << "Failed to save glyph map as '" << fileName << "'!" << Con::endl;
		return;
	}
	Con::COUT << "Saved glyph map as '" << fileName << "'!" << Con::endl;
}
namespace {
	auto UVN = pragma::console::client::register_command("debug_dump_font_glyph_map", &debug_dump_font_glyph_map, pragma::console::ConVarFlags::None, "Dumps the glyph map for the specified font to an image file.");
}

static void debug_font_glyph_map(pragma::NetworkState *state, pragma::BasePlayerComponent *pl, std::vector<std::string> &argv)
{
	auto &wgui = pragma::gui::WGUI::GetInstance();
	auto *el = static_cast<pragma::gui::types::WITexturedRect *>(wgui.GetBaseElement()->FindDescendantByName("dbg_glyph_map"));
	if(el) {
		el->RemoveSafely();
		return;
	}
	if(argv.empty()) {
		Con::CWAR << "No font specified!" << Con::endl;
		return;
	}
	auto &fontName = argv.front();
	auto font = pragma::gui::FontManager::GetFont(fontName);
	if(font == nullptr) {
		Con::CWAR << "No font by name '" << fontName << "' found!" << Con::endl;
		return;
	}
	auto glyphMap = font->GetGlyphMap();
	if(glyphMap == nullptr) {
		Con::CWAR << "Font '" << fontName << "' has invalid glyph map!" << Con::endl;
		return;
	}
	auto &glyphImg = glyphMap->GetImage();
	auto aspectRatio = glyphImg.GetWidth() / static_cast<float>(glyphImg.GetHeight());
	auto w = pragma::get_cengine()->GetRenderResolution().x;
	auto h = pragma::math::round(w / aspectRatio);
	auto scale = 5.f;
	w *= scale;
	h *= scale;
	el = wgui.Create<pragma::gui::types::WITexturedRect>();
	el->SetZPos(std::numeric_limits<int32_t>::max());
	el->SetName("dbg_glyph_map");
	el->SetTexture(*glyphMap);
	el->SetSize(w, h);
}
namespace {
	auto UVN = pragma::console::client::register_command("debug_font_glyph_map", &debug_font_glyph_map, pragma::console::ConVarFlags::None, "Displays the glyph map for the specified font.");
}

static void debug_dump_gui_tree(pragma::NetworkState *state, pragma::BasePlayerComponent *pl, std::vector<std::string> &argv)
{
	auto &wgui = pragma::gui::WGUI::GetInstance();
	auto *elRoot = pragma::debug::find_gui_element(argv);
	if(!elRoot)
		elRoot = wgui.GetBaseElement();
	if(!elRoot)
		return;

	std::stringstream ss;
	const std::string ANSI_RED = "\033[31m";
	const std::string ANSI_RESET = "\033[0m";

	std::function<void(pragma::gui::types::WIBase *, int, bool)> dumpGuiTree = [&](pragma::gui::types::WIBase *el, int depth, bool ancestorVisible) {
		if(!el)
			return;
		std::string indent(depth * 2, ' ');

		const auto &pos = el->GetPos();
		const auto &size = el->GetSize();

		Vector2i visPos {};
		Vector2i visSize {};
		el->GetVisibleBounds(visPos, visSize);

		bool isVisible = el->IsVisible();

		ss << indent << "[" << el->GetClass() << "]";
		ss << " Index: " << el->GetIndex();
		if(!el->GetName().empty())
			ss << " Name: \"" << el->GetName() << "\"";

		ss << " Pos: (" << pos.x << ", " << pos.y << ")";
		ss << " Size: (" << size.x << ", " << size.y << ")";

		ss << " VisBounds: ";
		ss << "Pos(" << visPos.x << ", " << visPos.y << ")";
		bool isVisBoundsZero = (visSize.x * visSize.y == 0);
		if(isVisBoundsZero)
			ss << ANSI_RED;
		ss << " Size(" << visSize.x << ", " << visSize.y << ")";
		if(isVisBoundsZero)
			ss << ANSI_RESET;

		ss << " Visible: ";
		if(ancestorVisible && !isVisible)
			ss << ANSI_RED;
		ss << (isVisible ? "true" : "false");
		if(!isVisible)
			ss << ANSI_RESET;

		ss << " ZPos: " << el->GetZPos();

		if(auto skinName = el->GetSkinName(); skinName.has_value() && !skinName->empty())
			ss << " Skin: \"" << *skinName << "\"";

		auto *textEl = dynamic_cast<pragma::gui::types::WIText *>(el);
		if(textEl)
			ss << " Text: \"" << textEl->GetText() << "\"";

		ss << "\n";

		auto *children = el->GetChildren();
		if(children) {
			for(size_t i = 0; i < children->size(); ++i) {
				if(auto *child = el->GetChild(static_cast<unsigned int>(i)))
					dumpGuiTree(child, depth + 1, ancestorVisible && isVisible);
			}
		}
	};

	dumpGuiTree(elRoot, 0, true);

	std::string filename = (argv.size() > 1) ? argv[1] : "temp/gui_tree_dump.txt";
	if(pragma::fs::write_file(filename, ss.str()))
		Con::COUT << std::format("Dumped GUI tree to {}", filename) << Con::endl;
	else
		Con::CWAR << std::format("Failed to dump GUI tree to {}", filename) << Con::endl;
}
namespace {
	auto UVN = pragma::console::client::register_command("debug_dump_gui_tree", &debug_dump_gui_tree, pragma::console::ConVarFlags::None, "Dumps the entire GUI tree to \"temp/gui_tree_dump.txt\".");
}
