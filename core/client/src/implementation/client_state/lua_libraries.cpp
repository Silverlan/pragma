// SPDX-FileCopyrightText: (c) 2025 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

module pragma.client;

import :client_state;

import pragma.audio.util;
import pragma.gui;
import pragma.platform;
import pragma.string.unicode;

static int log(lua::State *l, spdlog::level::level_enum logLevel)
{
	auto &el = Lua::Check<pragma::gui::types::WIBase>(l, 1);
	const char *msg = Lua::CheckString(l, 2);
	std::string loggerName = "ui_" + static_cast<std::string>(el.GetClass());
	int32_t argOffset = 2;
	auto n = lua::get_top(l) - argOffset; /* number of arguments */
	switch(n) {
	case 0:
		{
			Lua::logging::log_with_args<0>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 1:
		{
			Lua::logging::log_with_args<1>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 2:
		{
			Lua::logging::log_with_args<2>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 3:
		{
			Lua::logging::log_with_args<3>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 4:
		{
			Lua::logging::log_with_args<4>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 5:
		{
			Lua::logging::log_with_args<5>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 6:
		{
			Lua::logging::log_with_args<6>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 7:
		{
			Lua::logging::log_with_args<7>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 8:
		{
			Lua::logging::log_with_args<8>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 9:
		{
			Lua::logging::log_with_args<9>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	case 10:
		{
			Lua::logging::log_with_args<10>(loggerName, msg, logLevel, l, argOffset);
			break;
		}
	default:
		Lua::logging::log_with_args<0>(loggerName, msg, logLevel, l, argOffset);
		break;
	}
	return 0;
}

static std::vector<pragma::platform::Key> get_mapped_keys(const std::string &cvarName, uint32_t maxKeys = std::numeric_limits<uint32_t>::max())
{
	std::vector<pragma::platform::Key> mappedKeys;
	pragma::get_cengine()->GetMappedKeys(cvarName, mappedKeys, maxKeys);
	return mappedKeys;
}

static pragma::LuaInputBindingLayerRegister &get_input_binding_layer_register() { return pragma::get_cgame()->GetLuaInputBindingLayerRegister(); }
static std::shared_ptr<InputBindingLayer> create_input_binding_layer()
{
	auto layer = std::shared_ptr<InputBindingLayer> {new InputBindingLayer {}, [](InputBindingLayer *layer) {
		                                                 if(!pragma::math::is_flag_set(pragma::get_cgame()->GetGameFlags(), pragma::Game::GameFlags::ClosingGame))
			                                                 get_input_binding_layer_register().Remove(*layer);
		                                                 delete layer;
	                                                 }};
	get_input_binding_layer_register().Add(*layer);
	return layer;
}

static pragma::gui::types::WIBase *create_flexbox(pragma::CGame *game, pragma::gui::types::FlexDirection flexDir, pragma::gui::types::WIBase *parent = nullptr)
{
	auto *el = dynamic_cast<pragma::gui::types::FlexBox *>(Lua::gui::create(game, "flexbox", parent));
	if(!el)
		return nullptr;
	el->SetFlexDirection(flexDir);
	return el;
}

std::shared_ptr<const pragma::gui::FontInfo> Lua::gui::create_font(lua::State *l, const std::string &identifier, const std::string &fontSetName, pragma::FontSetFlag features, uint32_t size, bool reload)
{
	auto *fontSet = pragma::get_cengine()->FindFontSet(fontSetName);
	if(!fontSet)
		return nullptr;
	auto *fontFileData = fontSet->FindFontFileCandidate(features);
	if(!fontFileData)
		return nullptr;
	if(fontFileData->fontSizeAdjustment)
		size += *fontFileData->fontSizeAdjustment;
	pragma::gui::FontSettings settings {};
	settings.fontSize = size;
	return pragma::gui::FontManager::LoadFont(identifier.c_str(), fontFileData->fileName, settings, reload);
}
std::shared_ptr<const pragma::gui::FontInfo> Lua::gui::create_font(lua::State *l, const std::string &identifier, const std::string &fontSetName, pragma::FontSetFlag features, uint32_t size) { return create_font(l, identifier, fontSetName, features, size, false); }
std::shared_ptr<const pragma::gui::FontInfo> Lua::gui::get_font(lua::State *l, const std::string &identifier) { return pragma::gui::FontManager::GetFont(identifier); }

static void register_gui(Lua::Interface &lua)
{
	auto *l = lua.GetState();
	auto guiMod = luabind::module(l, "gui");
	guiMod[(luabind::def("create", static_cast<pragma::gui::types::WIBase *(*)(pragma::CGame *, const std::string &, pragma::gui::types::WIBase &, int32_t, int32_t, uint32_t, uint32_t, float, float, float, float)>(&Lua::gui::create)),
	  luabind::def("create", static_cast<pragma::gui::types::WIBase *(*)(pragma::CGame *, const std::string &, pragma::gui::types::WIBase &, int32_t, int32_t, uint32_t, uint32_t)>(&Lua::gui::create)), luabind::def("create", static_cast<pragma::gui::types::WIBase *(*)(pragma::CGame *, const std::string &, pragma::gui::types::WIBase &, int32_t, int32_t)>(&Lua::gui::create)),
	  luabind::def("create", static_cast<pragma::gui::types::WIBase *(*)(pragma::CGame *, const std::string &, pragma::gui::types::WIBase *)>(&Lua::gui::create)), luabind::def("create", static_cast<pragma::gui::types::WIBase *(*)(pragma::CGame *, const std::string &)>(&Lua::gui::create)),

	  luabind::def("create_hbox", +[](pragma::CGame *game, pragma::gui::types::WIBase *parent) { return create_flexbox(game, pragma::gui::types::FlexDirection::Horizontal, parent); }),
	  luabind::def("create_hbox", +[](pragma::CGame *game) { return create_flexbox(game, pragma::gui::types::FlexDirection::Horizontal); }),
	  luabind::def("create_vbox", +[](pragma::CGame *game, pragma::gui::types::WIBase *parent) { return create_flexbox(game, pragma::gui::types::FlexDirection::Vertical, parent); }),
	  luabind::def("create_vbox", +[](pragma::CGame *game) { return create_flexbox(game, pragma::gui::types::FlexDirection::Vertical); }),

	  luabind::def("create_label", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const std::string &, pragma::gui::types::WIBase &, int32_t, int32_t)>(&Lua::gui::create_label)), luabind::def("create_label", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const std::string &, pragma::gui::types::WIBase &)>(&Lua::gui::create_label)),
	  luabind::def("create_label", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const std::string &)>(&Lua::gui::create_label)),

	  luabind::def("create_button", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const std::string &, pragma::gui::types::WIBase &, int32_t, int32_t)>(&Lua::gui::create_button)), luabind::def("create_button", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const std::string &, pragma::gui::types::WIBase &)>(&Lua::gui::create_button)),
	  luabind::def("create_button", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const std::string &)>(&Lua::gui::create_button)),

	  luabind::def("create_checkbox", static_cast<Lua::opt<Lua::mult<Lua::type<pragma::gui::types::WIBase>, Lua::type<pragma::gui::types::WIBase>, Lua::type<pragma::gui::types::WIBase>>> (*)(lua::State *, const std::string &, pragma::gui::types::WIBase &)>(&Lua::gui::create_checkbox)),
	  luabind::def("create_checkbox", static_cast<Lua::opt<Lua::mult<Lua::type<pragma::gui::types::WIBase>, Lua::type<pragma::gui::types::WIBase>, Lua::type<pragma::gui::types::WIBase>>> (*)(lua::State *, const std::string &)>(&Lua::gui::create_checkbox)),

	  luabind::def("register", &Lua::gui::register_element), luabind::def("get_base_element", static_cast<pragma::gui::types::WIBase *(*)(const prosper::Window &)>(&Lua::gui::get_base_element)), luabind::def("get_base_element", static_cast<pragma::gui::types::WIBase *(*)()>(&Lua::gui::get_base_element)),

	  luabind::def("create_render_target", &Lua::gui::create_render_target), luabind::def("create_color_image", &Lua::gui::create_color_image),

	  luabind::def("get_element_at_position", static_cast<pragma::gui::types::WIBase *(*)(lua::State *)>(&Lua::gui::get_element_at_position)), luabind::def("get_element_at_position", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, prosper::Window *)>(&Lua::gui::get_element_at_position)),
	  luabind::def("get_element_at_position", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, prosper::Window *, pragma::gui::types::WIBase *)>(&Lua::gui::get_element_at_position)),
	  luabind::def("get_element_at_position", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, prosper::Window *, pragma::gui::types::WIBase *, int32_t, int32_t)>(&Lua::gui::get_element_at_position)),
	  luabind::def("get_element_at_position", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, prosper::Window *, pragma::gui::types::WIBase *, int32_t, int32_t, const Lua::func<bool, pragma::gui::types::WIBase> &)>(&Lua::gui::get_element_at_position)),

	  luabind::def("get_element_under_cursor", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const Lua::func<bool, pragma::gui::types::WIBase> &)>(&Lua::gui::get_element_under_cursor)),
	  luabind::def("get_element_under_cursor", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const prosper::Window *, const Lua::func<bool, pragma::gui::types::WIBase> &)>(&Lua::gui::get_element_under_cursor)),
	  luabind::def("get_element_under_cursor", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const prosper::Window *)>(&Lua::gui::get_element_under_cursor)),
	  luabind::def("get_element_under_cursor", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, const prosper::Window *)>(&Lua::gui::get_element_under_cursor), luabind::default_parameter_policy<2, static_cast<const prosper::Window *>(nullptr)> {}),
	  luabind::def("get_element_under_cursor", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, pragma::gui::types::WIBase &)>(&Lua::gui::get_element_under_cursor)),

	  luabind::def("find_focused_window", static_cast<prosper::Window *(*)()>([]() -> prosper::Window * { return pragma::gui::WGUI::GetInstance().FindFocusedWindow(); }), luabind::pointer_policy<0> {}),
	  luabind::def("get_primary_window", static_cast<prosper::Window *(*)()>([]() -> prosper::Window * { return &pragma::get_cengine()->GetRenderContext().GetWindow(); }), luabind::pointer_policy<0> {}),
		luabind::def("get_windows", +[]() -> std::vector<prosper::Window*> {
			auto &windows = pragma::get_cengine()->GetRenderContext().GetWindows();
			std::vector<prosper::Window*> pwindows;
			pwindows.reserve(windows.size());
			for (auto &window : windows)
				pwindows.push_back(window.get());
			return pwindows;
		}),
		luabind::def("find_window_root_element", +[](const prosper::Window &window) -> pragma::gui::WIHandle {
			auto *el = pragma::gui::WGUI::GetInstance().FindWindowRootElement(window);
			if (!el)
				return {};
			return el->GetHandle();
		}),
	  luabind::def(
	    "get_primary_monitor", +[]() -> pragma::platform::Monitor { return pragma::platform::get_primary_monitor(); }),
	  luabind::def("find_window_under_cursor", static_cast<prosper::Window *(*)()>([]() -> prosper::Window * { return pragma::gui::WGUI::GetInstance().FindWindowUnderCursor(); }), luabind::pointer_policy<0> {}),

	  luabind::def("get_focused_element", static_cast<pragma::gui::types::WIBase *(*)(lua::State *)>(&Lua::gui::get_focused_element)), luabind::def("get_focused_element", static_cast<pragma::gui::types::WIBase *(*)(lua::State *, prosper::Window &)>(&Lua::gui::get_focused_element)),
#ifdef ENABLE_GUI_LUA_STATE
	  luabind::def("register_skin", static_cast<bool (*)(lua::State *, const std::string &, const luabind::tableT<void> &, const luabind::tableT<void> &)>(&Lua::gui::register_skin)),
	  luabind::def("register_skin", static_cast<bool (*)(lua::State *, const std::string &, const luabind::tableT<void> &, const luabind::tableT<void> &, const std::string &)>(&Lua::gui::register_skin)), luabind::def("register_default_skin", &Lua::gui::register_default_skin),
#endif
	  luabind::def("register_json_skin", &Lua::gui::register_json_skin),
	  luabind::def(
	    "set_focus_enabled", +[](const prosper::Window &window, bool focusEnabled) { pragma::gui::WGUI::GetInstance().SetFocusEnabled(window, focusEnabled); }),
	  luabind::def(
	    "is_focus_enabled", +[](const prosper::Window &window) { return pragma::gui::WGUI::GetInstance().IsFocusEnabled(window); }),
	    luabind::def("load_skin", +[](const std::string &name) -> bool {
		    auto *skin = pragma::gui::WGUI::GetInstance().LoadSkin(name);
	    	return (skin != nullptr);
	    }),
	  luabind::def("set_skin", Lua::gui::set_skin), luabind::def("skin_exists", Lua::gui::skin_exists), luabind::def("get_cursor", Lua::gui::get_cursor), luabind::def("set_cursor", Lua::gui::set_cursor),
	  luabind::def("get_cursor_input_mode", Lua::gui::get_cursor_input_mode), luabind::def("set_cursor_input_mode", Lua::gui::set_cursor_input_mode), luabind::def("get_window_size", Lua::gui::get_window_size),
	  luabind::def("inject_mouse_input", static_cast<bool (*)(pragma::platform::MouseButton, pragma::platform::KeyState, pragma::platform::Modifier, const Vector2i &)>(&Lua::gui::inject_mouse_input)),
	  luabind::def("inject_mouse_input", static_cast<bool (*)(pragma::platform::MouseButton, pragma::platform::KeyState, pragma::platform::Modifier)>(&Lua::gui::inject_mouse_input)), luabind::def("inject_keyboard_input", Lua::gui::inject_keyboard_input), luabind::def("inject_char_input", Lua::gui::inject_char_input),
	  luabind::def("inject_scroll_input", static_cast<bool (*)(lua::State *, const Vector2 &, const Vector2i &)>(&Lua::gui::inject_scroll_input)), luabind::def("inject_scroll_input", static_cast<bool (*)(lua::State *, const Vector2 &)>(&Lua::gui::inject_scroll_input)),
	  luabind::def("find_element_by_name", static_cast<pragma::gui::types::WIBase *(*)(const std::string &)>([](const std::string &name) -> pragma::gui::types::WIBase * {
		  auto *p = pragma::gui::WGUI::GetInstance().GetBaseElement();
		  if(p == nullptr)
			  return nullptr;
		  return p->FindDescendantByName(name);
	  })),
	  luabind::def("find_element_by_index", static_cast<pragma::gui::types::WIBase *(*)(uint64_t)>([](uint64_t idx) -> pragma::gui::types::WIBase * { return pragma::gui::WGUI::GetInstance().FindByIndex(idx); })),
	  luabind::def("find_elements_by_name", static_cast<luabind::tableT<pragma::gui::types::WIBase> (*)(lua::State *, const std::string &)>([](lua::State *l, const std::string &name) -> luabind::tableT<pragma::gui::types::WIBase> {
		  std::vector<pragma::gui::WIHandle> results {};
		  auto t = luabind::newtable(l);
		  auto *p = pragma::gui::WGUI::GetInstance().GetBaseElement();
		  if(p != nullptr)
			  p->FindDescendantsByName(name, results);
		  auto idx = 1;
		  for(auto &hEl : results) {
			  if(hEl.IsValid() == false)
				  continue;
			  t[idx++] = pragma::gui::WGUILuaInterface::GetLuaObject(l, *hEl.get());
		  }
		  return t;
	  })),
	  luabind::def("find_elements_by_class", static_cast<luabind::tableT<pragma::gui::types::WIBase> (*)(lua::State *, const std::string &)>([](lua::State *l, const std::string &className) -> luabind::tableT<pragma::gui::types::WIBase> {
		  auto t = luabind::newtable(l);
		  auto *p = pragma::gui::WGUI::GetInstance().GetBaseElement();
		  if(p == nullptr)
			  return t;
		  uint32_t idx = 1;
		  std::function<void(pragma::gui::types::WIBase &)> fIterateChildren = nullptr;
		  fIterateChildren = [l, &fIterateChildren, &className, &t, &idx](pragma::gui::types::WIBase &el) mutable {
			  if(pragma::string::compare(el.GetClass().c_str(), className.c_str(), false))
				  t[idx++] = pragma::gui::WGUILuaInterface::GetLuaObject(l, el);
			  for(auto &hChild : *el.GetChildren()) {
				  if(hChild.IsValid() == false)
					  continue;
				  fIterateChildren(*hChild.get());
			  }
		  };
		  fIterateChildren(*p);
		  return t;
	  })),
	  luabind::def("get_console", &pragma::gui::types::WIConsole::GetConsole), luabind::def("open_console", &pragma::gui::types::WIConsole::Open), luabind::def("close_console", &pragma::gui::types::WIConsole::Close), luabind::def("is_console_open", static_cast<bool (*)(lua::State *)>([](lua::State *l) -> bool {
		  auto *pConsole = pragma::gui::types::WIConsole::GetConsole();
		  auto *pFrame = pConsole ? pConsole->GetFrame() : nullptr;
		  return pFrame ? pFrame->IsVisible() : false;
	  })),
	  luabind::def("get_delta_time", static_cast<float (*)(lua::State *)>([](lua::State *l) -> float { return pragma::gui::WGUI::GetInstance().GetDeltaTime(); })), luabind::def("get_base_elements", static_cast<luabind::tableT<pragma::gui::types::WIBase> (*)(lua::State *)>([](lua::State *l) -> luabind::tableT<pragma::gui::types::WIBase> {
		  auto &els = pragma::gui::WGUI::GetInstance().GetBaseElements();
		  auto t = luabind::newtable(l);
		  int32_t idx = 1;
		  for(auto &hEl : els) {
			  if(hEl.IsValid() == false)
				  continue;
			  auto o = pragma::gui::WGUILuaInterface::GetLuaObject(l, const_cast<pragma::gui::types::WIBase &>(*hEl.get()));
			  t[idx++] = o;
		  }
		  return t;
	  })),
	  luabind::def("get_delta_time", static_cast<float (*)(lua::State *)>([](lua::State *l) -> float { return pragma::gui::WGUI::GetInstance().GetDeltaTime(); })),
	  luabind::def("get_next_gui_element_index", static_cast<uint64_t (*)(lua::State *)>([](lua::State *l) -> uint64_t { return pragma::gui::WGUI::GetInstance().GetNextGuiElementIndex(); })),
	  luabind::def("add_base_element", static_cast<pragma::gui::types::WIBase *(*)(const prosper::Window &)>([](const prosper::Window &window) -> pragma::gui::types::WIBase * { return pragma::gui::WGUI::GetInstance().AddBaseElement(&window); })),
	  luabind::def("add_base_element", static_cast<pragma::gui::types::WIBase *(*)()>([]() -> pragma::gui::types::WIBase * { return pragma::gui::WGUI::GetInstance().AddBaseElement(); })),
	  luabind::def(
	    "get_supported_video_modes", +[]() -> auto{
		    auto &context = pragma::gui::WGUI::GetInstance().GetContext();
		    auto &window = context.GetWindow();
		    auto *monitor = window->GetMonitor();
		    auto primaryMonitor = pragma::platform::get_primary_monitor();
		    if(monitor == nullptr)
			    monitor = &primaryMonitor;
		    return monitor->GetSupportedVideoModes();
	    }),
		  luabind::def("open_main_menu",+[](pragma::ClientState *cl) { cl->OpenMainMenu();
			}),
		  luabind::def("close_main_menu",+[](pragma::ClientState *cl) { cl->CloseMainMenu();
			}),
		  luabind::def("is_main_menu_open",+[](pragma::ClientState *cl) -> bool { return cl->IsMainMenuOpen();
		}),
	  luabind::def(
	    "reload_text_elements", +[]() {
		    auto &baseElements = pragma::gui::WGUI::GetInstance().GetBaseElements();
		    std::function<void(pragma::gui::types::WIBase &)> updateTextElements = nullptr;
		    updateTextElements = [&updateTextElements](pragma::gui::types::WIBase &el) {
			    if(typeid(el) == typeid(pragma::gui::types::WIText)) {
				    static_cast<pragma::gui::types::WIText &>(el).ReloadFont();
				    static_cast<pragma::gui::types::WIText &>(el).SizeToContents();
			    }
			    for(auto &hEl : *el.GetChildren()) {
				    if(!hEl.IsValid())
					    continue;
				    updateTextElements(*hEl.get());
			    }
		    };
		    for(auto &hEl : baseElements) {
			    if(!hEl.IsValid())
				    continue;
			    updateTextElements(const_cast<pragma::gui::types::WIBase &>(*hEl.get()));
		    }
	    }),
		luabind::def("create_font", static_cast<std::shared_ptr<const pragma::gui::FontInfo> (*)(lua::State *, const std::string &, const std::string &, pragma::FontSetFlag, uint32_t, bool)>(Lua::gui::create_font)),
		luabind::def("create_font", static_cast<std::shared_ptr<const pragma::gui::FontInfo> (*)(lua::State *, const std::string &, const std::string &, pragma::FontSetFlag, uint32_t)>(Lua::gui::create_font)), luabind::def("get_font", Lua::gui::get_font),
		luabind::def("get_default_font_set_name", &pragma::CEngine::GetDefaultFontSetName),
		luabind::def(
		  "get_font_sets", +[]() -> std::vector<std::string> {
			  std::vector<std::string> fontSets;
			  auto &fontSetMap = pragma::get_cengine()->GetFontSets();
			  fontSets.reserve(fontSetMap.size());
			  for(auto &[name, fontSet] : fontSetMap)
		  		fontSets.push_back(name);
			  return fontSets;
		}),
		luabind::def("set_font_alias", &pragma::gui::FontManager::SetFontAlias),
		luabind::def("resolve_font_alias", &pragma::gui::FontManager::ResolveFontAlias)
	)];

	Lua::RegisterLibraryEnums(l, "gui",
	  {{"FONT_FEATURE_FLAG_NONE", pragma::math::to_integral(pragma::FontSetFlag::None)}, {"FONT_FEATURE_FLAG_BOLD_BIT", pragma::math::to_integral(pragma::FontSetFlag::Bold)}, {"FONT_FEATURE_FLAG_ITALIC_BIT", pragma::math::to_integral(pragma::FontSetFlag::Italic)},
	    {"FONT_FEATURE_FLAG_MONO_BIT", pragma::math::to_integral(pragma::FontSetFlag::Mono)}, {"FONT_FEATURE_FLAG_SERIF_BIT", pragma::math::to_integral(pragma::FontSetFlag::Serif)}, {"FONT_FEATURE_FLAG_SANS_BIT", pragma::math::to_integral(pragma::FontSetFlag::Sans)}});

	luabind::globals(l)["gui"]["ANCHOR_EDGE_LEFT"] = pragma::gui::Anchor::Edge::Left;
	luabind::globals(l)["gui"]["ANCHOR_EDGE_RIGHT"] = pragma::gui::Anchor::Edge::Right;
	luabind::globals(l)["gui"]["ANCHOR_EDGE_TOP"] = pragma::gui::Anchor::Edge::Top;
	luabind::globals(l)["gui"]["ANCHOR_EDGE_BOTTOM"] = pragma::gui::Anchor::Edge::Bottom;
	luabind::globals(l)["gui"]["ANCHOR_EDGE_HORIZONTAL_CENTER"] = pragma::gui::Anchor::Edge::HorizontalCenter;
	luabind::globals(l)["gui"]["ANCHOR_EDGE_VERTICAL_CENTER"] = pragma::gui::Anchor::Edge::VerticalCenter;
	static_assert(pragma::math::to_integral(pragma::gui::Anchor::Edge::Count) == 6, "Update enum registration when new enum values are added!");

	luabind::globals(l)["gui"]["CHANGE_SOURCE_LAYOUT"] = pragma::gui::ChangeSource::Layout;
	luabind::globals(l)["gui"]["CHANGE_SOURCE_USER"] = pragma::gui::ChangeSource::User;
	luabind::globals(l)["gui"]["CHANGE_SOURCE_CONTENT"] = pragma::gui::ChangeSource::Content;
	static_assert(pragma::math::to_integral(pragma::gui::ChangeSource::Count) == 3, "Update enum registration when new enum values are added!");

	luabind::globals(l)["gui"]["ALIGNMENT_NONE"] = pragma::gui::Alignment::None;
	luabind::globals(l)["gui"]["ALIGNMENT_START"] = pragma::gui::Alignment::Start;
	luabind::globals(l)["gui"]["ALIGNMENT_CENTER"] = pragma::gui::Alignment::Center;
	luabind::globals(l)["gui"]["ALIGNMENT_END"] = pragma::gui::Alignment::End;
	luabind::globals(l)["gui"]["ALIGNMENT_FILL"] = pragma::gui::Alignment::Fill;
	static_assert(pragma::math::to_integral(pragma::gui::Alignment::Count) == 5, "Update enum registration when new enum values are added!");

	luabind::globals(l)["gui"]["STATE_NONE"] = pragma::gui::ElementStateFlags::None;
	luabind::globals(l)["gui"]["STATE_HOVER"] = pragma::gui::ElementStateFlags::Hover;
	luabind::globals(l)["gui"]["STATE_PRESSED"] = pragma::gui::ElementStateFlags::Pressed;
	luabind::globals(l)["gui"]["STATE_FOCUSED"] = pragma::gui::ElementStateFlags::Focused;

	luabind::globals(l)["gui"]["STATE_DISABLED"] = pragma::gui::ElementStateFlags::Disabled;
	luabind::globals(l)["gui"]["STATE_SELECTED"] = pragma::gui::ElementStateFlags::Selected;
	luabind::globals(l)["gui"]["STATE_CHECKED"] = pragma::gui::ElementStateFlags::Checked;
	luabind::globals(l)["gui"]["STATE_ERROR"] = pragma::gui::ElementStateFlags::Error;
	static_assert(pragma::math::to_integral(pragma::gui::ElementStateFlags::Last) == 64, "Update enum registration when new enum values are added!");

	luabind::globals(l)["gui"]["CURSOR_SHAPE_DEFAULT"] = pragma::platform::Cursor::Shape::Default;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_HIDDEN"] = pragma::platform::Cursor::Shape::Hidden;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_ARROW"] = pragma::platform::Cursor::Shape::Arrow;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_IBEAM"] = pragma::platform::Cursor::Shape::IBeam;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_CROSSHAIR"] = pragma::platform::Cursor::Shape::Crosshair;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_HAND"] = pragma::platform::Cursor::Shape::Hand;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_HRESIZE"] = pragma::platform::Cursor::Shape::HResize;
	luabind::globals(l)["gui"]["CURSOR_SHAPE_VRESIZE"] = pragma::platform::Cursor::Shape::VResize;

	luabind::globals(l)["gui"]["CURSOR_MODE_DISABLED"] = pragma::platform::CursorMode::Disabled;
	luabind::globals(l)["gui"]["CURSOR_MODE_HIDDEN"] = pragma::platform::CursorMode::Hidden;
	luabind::globals(l)["gui"]["CURSOR_MODE_NORMAL"] = pragma::platform::CursorMode::Normal;

	auto videoModeDef = luabind::class_<pragma::platform::Monitor::VideoMode>("VideoMode");
	videoModeDef.def(
	  "__tostring", +[](const pragma::platform::Monitor::VideoMode &videoMode) -> std::string {
		  std::stringstream ss;
		  ss << "VideoMode[resolution:";
		  ss << videoMode.width << "x" << videoMode.height << "][";
		  ss << "refreshRate:" << videoMode.refreshRate << "]";
		  return ss.str();
	  });
	videoModeDef.def_readonly("width", &pragma::platform::Monitor::VideoMode::width);
	videoModeDef.def_readonly("height", &pragma::platform::Monitor::VideoMode::height);
	videoModeDef.def_readonly("redBits", &pragma::platform::Monitor::VideoMode::redBits);
	videoModeDef.def_readonly("greenBits", &pragma::platform::Monitor::VideoMode::greenBits);
	videoModeDef.def_readonly("blueBits", &pragma::platform::Monitor::VideoMode::blueBits);
	videoModeDef.def_readonly("refreshRate", &pragma::platform::Monitor::VideoMode::refreshRate);
	guiMod[videoModeDef];

	auto wiElementClassDef = luabind::class_<pragma::gui::types::WIBase>("Element");
	Lua::WIBase::register_class(wiElementClassDef);
	guiMod[wiElementClassDef];

	auto locDef = luabind::class_<pragma::gui::Loc>("Loc");
	locDef.def_readwrite("key", &pragma::gui::Loc::key);
	locDef.def("Resolve", &pragma::gui::Loc::Resolve);
	locDef.def("IsValid", &pragma::gui::Loc::IsValid);
	guiMod[locDef];
	pragma::LuaCore::define_custom_constructor<pragma::gui::Loc, +[](const std::string &key) -> pragma::gui::Loc { return pragma::gui::Loc {key}; }, const std::string &>(lua.GetState());
	pragma::LuaCore::define_custom_constructor<pragma::gui::Loc,
	  +[](const std::string &key, const luabind::tableT<void> &args) -> pragma::gui::Loc {
		  std::vector<pragma::gui::Loc::FormatArg> locArgs;
		  for(luabind::iterator it {args}, end; it != end; ++it) {
			  auto val = *it;

			  if(auto *utf8Str = luabind::object_cast_nothrow<pragma::string::Utf8String *>(val, static_cast<pragma::string::Utf8String *>(nullptr))) {
				  locArgs.push_back(*utf8Str);
				  continue;
			  }

			  if(auto *loc = luabind::object_cast_nothrow<pragma::gui::Loc *>(val, static_cast<pragma::gui::Loc *>(nullptr))) {
				  locArgs.push_back(*loc);
				  continue;
			  }

			  auto str = luabind::to_string(val);
			  locArgs.push_back(pragma::string::Utf8String {str});
		  }
		  return pragma::gui::Loc {key, locArgs};
	  },
	  const std::string &, const luabind::tableT<void> &>(lua.GetState());

	luabind::object oLogger = luabind::globals(l)["gui"];
	oLogger = oLogger["Element"];
	Lua::logging::add_log_func<spdlog::level::trace, &log>(l, oLogger, "LogTrace");
	Lua::logging::add_log_func<spdlog::level::debug, &log>(l, oLogger, "LogDebug");
	Lua::logging::add_log_func<spdlog::level::info, &log>(l, oLogger, "LogInfo");
	Lua::logging::add_log_func<spdlog::level::warn, &log>(l, oLogger, "LogWarn");
	Lua::logging::add_log_func<spdlog::level::err, &log>(l, oLogger, "LogErr");
	Lua::logging::add_log_func<spdlog::level::critical, &log>(l, oLogger, "LogCritical");

	auto defDrawToTex = luabind::class_<Lua::gui::DrawToTextureInfo>("DrawToTextureInfo");
	defDrawToTex.def(luabind::constructor<>());
	defDrawToTex.def_readwrite("enableMsaa", &Lua::gui::DrawToTextureInfo::enableMsaa);
	defDrawToTex.def_readwrite("useStencil", &Lua::gui::DrawToTextureInfo::useStencil);
	defDrawToTex.def_readwrite("width", &Lua::gui::DrawToTextureInfo::width);
	defDrawToTex.def_readwrite("height", &Lua::gui::DrawToTextureInfo::height);
	defDrawToTex.def_readwrite("clearColor", &Lua::gui::DrawToTextureInfo::clearColor);
	defDrawToTex.def_readwrite("resolvedImage", &Lua::gui::DrawToTextureInfo::resolvedImage);
	defDrawToTex.def_readwrite("commandBuffer", &Lua::gui::DrawToTextureInfo::commandBuffer);
	guiMod[defDrawToTex];

	auto defStyle = luabind::class_<pragma::gui::Style>("Style");
	defStyle.def(
	  "GetPropertyValue", +[](lua::State *l, const pragma::gui::Style &style, std::string_view name, udm::Type type) {
		  return udm::visit(type, [l, &style, &name](auto tag) -> luabind::object {
			  using T = decltype(tag)::type;
			  if constexpr(pragma::gui::is_valid_style_property_type<T>) {
				  auto val = style.GetPropertyValue<T>(name, false);
				  return luabind::object {l, val};
			  }
			  else
				  return luabind::object {}; // Using Lua::nil here causes linker errors with MSVC (compiler bug)
		  });
	  });
	defStyle.def("LogInvalidProperty", +[](lua::State *l, const pragma::gui::Style &style, std::string_view name) { style.LogInvalidProperty(name); });
	guiMod[defStyle];

	// Custom Classes
	auto wiBaseWIElement = luabind::class_<pragma::gui::types::WILuaBase, luabind::bases<pragma::gui::types::WIBase>, pragma::LuaCore::WILuaBaseHolder>("Base");
	wiBaseWIElement.def(luabind::constructor<>());
	wiBaseWIElement.def("OnInitialize", &pragma::gui::types::WILuaBase::Lua_OnInitialize, &pragma::gui::types::WILuaBase::default_OnInitialize);
	wiBaseWIElement.def("OnThink", &pragma::gui::types::WILuaBase::Lua_OnThink, &pragma::gui::types::WILuaBase::default_OnThink);
	wiBaseWIElement.def("OnInitialThink", &pragma::gui::types::WILuaBase::Lua_OnFirstThink, &pragma::gui::types::WILuaBase::default_OnFirstThink);
	wiBaseWIElement.def("MouseCallback", &pragma::gui::types::WILuaBase::Lua_MouseCallback, &pragma::gui::types::WILuaBase::default_MouseCallback);
	wiBaseWIElement.def("KeyboardCallback", &pragma::gui::types::WILuaBase::Lua_KeyboardCallback, &pragma::gui::types::WILuaBase::default_KeyboardCallback);
	wiBaseWIElement.def("CharCallback", &pragma::gui::types::WILuaBase::Lua_CharCallback, &pragma::gui::types::WILuaBase::default_CharCallback);
	wiBaseWIElement.def("ScrollCallback", &pragma::gui::types::WILuaBase::Lua_ScrollCallback, &pragma::gui::types::WILuaBase::default_ScrollCallback);
	wiBaseWIElement.def("OnUpdate", &pragma::gui::types::WILuaBase::Lua_OnUpdate, &pragma::gui::types::WILuaBase::default_OnUpdate);
	wiBaseWIElement.def("OnVisibilityChanged", &pragma::gui::types::WILuaBase::Lua_OnSetVisible, &pragma::gui::types::WILuaBase::default_OnSetVisible);
	wiBaseWIElement.def("OnPosChanged", &pragma::gui::types::WILuaBase::Lua_OnPosChanged, &pragma::gui::types::WILuaBase::default_OnPosChanged);
	wiBaseWIElement.def("OnSizeChanged", &pragma::gui::types::WILuaBase::Lua_OnSizeChanged, &pragma::gui::types::WILuaBase::default_OnSizeChanged);
	wiBaseWIElement.def("OnColorChanged", &pragma::gui::types::WILuaBase::Lua_OnSetColor, &pragma::gui::types::WILuaBase::default_OnSetColor);
	wiBaseWIElement.def("OnAlphaChanged", &pragma::gui::types::WILuaBase::Lua_OnSetAlpha, &pragma::gui::types::WILuaBase::default_OnSetAlpha);
	wiBaseWIElement.def("CheckPosInBounds", &pragma::gui::types::WILuaBase::Lua_CheckPosInBounds, &pragma::gui::types::WILuaBase::default_CheckPosInBounds);
	wiBaseWIElement.def("OnDraw", &pragma::gui::types::WILuaBase::Lua_Render, &pragma::gui::types::WILuaBase::default_Render);
	wiBaseWIElement.def("OnCursorEntered", &pragma::gui::types::WILuaBase::Lua_OnCursorEntered, &pragma::gui::types::WILuaBase::default_OnCursorEntered);
	wiBaseWIElement.def("OnCursorExited", &pragma::gui::types::WILuaBase::Lua_OnCursorExited, &pragma::gui::types::WILuaBase::default_OnCursorExited);
	wiBaseWIElement.def("OnFileDragEntered", &pragma::gui::types::WILuaBase::Lua_OnFileDragEntered, &pragma::gui::types::WILuaBase::default_OnFileDragEntered);
	wiBaseWIElement.def("OnFileDragExited", &pragma::gui::types::WILuaBase::Lua_OnFileDragExited, &pragma::gui::types::WILuaBase::default_OnFileDragExited);
	wiBaseWIElement.def("OnFilesDropped", &pragma::gui::types::WILuaBase::Lua_OnFilesDropped, &pragma::gui::types::WILuaBase::default_OnFilesDropped);
	wiBaseWIElement.def("OnFocusGained", &pragma::gui::types::WILuaBase::Lua_OnFocusGained, &pragma::gui::types::WILuaBase::default_OnFocusGained);
	wiBaseWIElement.def("OnFocusKilled", &pragma::gui::types::WILuaBase::Lua_OnFocusKilled, &pragma::gui::types::WILuaBase::default_OnFocusKilled);
	wiBaseWIElement.def("OnRemove", &pragma::gui::types::WILuaBase::Lua_OnRemove, &pragma::gui::types::WILuaBase::default_OnRemove);
	wiBaseWIElement.def("SetRenderCommandBuffer", &pragma::gui::types::WILuaBase::SetRenderCommandBuffer);
	guiMod[wiBaseWIElement];
	//

	// Class specific handles have to also be defined in CGame::InitializeGUIElement and WGUIHandleFactory!
	auto wiShapeClassDef = luabind::class_<pragma::gui::types::WIShape, pragma::gui::types::WIBase>("Shape");
	Lua::WIShape::register_class(wiShapeClassDef);
	guiMod[wiShapeClassDef];

	auto wiButtonClassDef = luabind::class_<pragma::gui::types::WIButton, pragma::gui::types::WIBase>("Button");
	Lua::WIButton::register_class(wiButtonClassDef);
	guiMod[wiButtonClassDef];

	auto wiTexturedShapeClassDef = luabind::class_<pragma::gui::types::WITexturedShape, luabind::bases<pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("TexturedShape");
	Lua::WITexturedShape::register_class(wiTexturedShapeClassDef);
	guiMod[wiTexturedShapeClassDef];

	auto wiIconClassDef = luabind::class_<pragma::gui::types::WIIcon, luabind::bases<pragma::gui::types::WITexturedShape, pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("Icon");
	Lua::WIIcon::register_class(wiIconClassDef);
	guiMod[wiIconClassDef];

	auto wiSilkIconClassDef = luabind::class_<pragma::gui::types::WISilkIcon, luabind::bases<pragma::gui::types::WIIcon, pragma::gui::types::WITexturedShape, pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("SilkIcon");
	Lua::WISilkIcon::register_class(wiSilkIconClassDef);
	guiMod[wiSilkIconClassDef];

	auto wiArrowClassDef = luabind::class_<pragma::gui::types::WIArrow, luabind::bases<pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("Arrow");
	Lua::WIArrow::register_class(wiArrowClassDef);
	guiMod[wiArrowClassDef];

	auto wiCheckboxClassDef = luabind::class_<pragma::gui::types::WICheckbox, luabind::bases<pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("Checkbox");
	Lua::WICheckbox::register_class(wiCheckboxClassDef);
	guiMod[wiCheckboxClassDef];

	auto wiTransformableClassDef = luabind::class_<pragma::gui::types::WITransformable, pragma::gui::types::WIBase>("Transformable");
	Lua::WITransformable::register_class(wiTransformableClassDef);
	guiMod[wiTransformableClassDef];

	auto wiSnapAreaClassDef = luabind::class_<pragma::gui::types::WISnapArea, pragma::gui::types::WIBase>("SnapArea");
	wiSnapAreaClassDef.def("GetTriggerArea", &pragma::gui::types::WISnapArea::GetTriggerArea);
	guiMod[wiSnapAreaClassDef];

	auto wiDebugDepthTextureClassDef = luabind::class_<pragma::gui::types::WIDebugDepthTexture, pragma::gui::types::WIBase>("DebugDepthTexture");
	wiDebugDepthTextureClassDef.def("SetContrastFactor", &pragma::gui::types::WIDebugDepthTexture::SetContrastFactor);
	wiDebugDepthTextureClassDef.def("GetContrastFactor", &pragma::gui::types::WIDebugDepthTexture::GetContrastFactor);
	wiDebugDepthTextureClassDef.def("SetTexture", static_cast<void (pragma::gui::types::WIDebugDepthTexture::*)(prosper::Texture &, bool)>(&pragma::gui::types::WIDebugDepthTexture::SetTexture));
	wiDebugDepthTextureClassDef.def("SetTexture", static_cast<void (pragma::gui::types::WIDebugDepthTexture::*)(prosper::Texture &, bool)>(&pragma::gui::types::WIDebugDepthTexture::SetTexture), luabind::default_parameter_policy<3, false> {});
	guiMod[wiDebugDepthTextureClassDef];

	auto wiDebugShadowMapClassDef = luabind::class_<pragma::gui::types::WIDebugShadowMap, pragma::gui::types::WIBase>("DebugShadowMap");
	wiDebugShadowMapClassDef.def("SetContrastFactor", &pragma::gui::types::WIDebugShadowMap::SetContrastFactor);
	wiDebugShadowMapClassDef.def("GetContrastFactor", &pragma::gui::types::WIDebugShadowMap::GetContrastFactor);
	wiDebugShadowMapClassDef.def("SetShadowMapSize", &pragma::gui::types::WIDebugShadowMap::SetShadowMapSize);
	wiDebugShadowMapClassDef.def("SetLightSource", &pragma::gui::types::WIDebugShadowMap::SetLightSource);
	guiMod[wiDebugShadowMapClassDef];

	auto wiDebugSsaoClassDef = luabind::class_<pragma::gui::types::WIDebugSSAO, luabind::bases<pragma::gui::types::WITexturedShape, pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("DebugSSAO");
	wiDebugSsaoClassDef.def("SetUseBlurredSSAOImage", &pragma::gui::types::WIDebugSSAO::SetUseBlurredSSAOImage);
	guiMod[wiDebugSsaoClassDef];

	auto wiProgressBarClassDef = luabind::class_<pragma::gui::types::WIProgressBar, pragma::gui::types::WIBase>("ProgressBar");
	Lua::WIProgressBar::register_class(wiProgressBarClassDef);
	guiMod[wiProgressBarClassDef];

	auto wiTooltipClassDef = luabind::class_<pragma::gui::types::WITooltip, pragma::gui::types::WIBase>("Tooltip");
	wiTooltipClassDef.def("SetText", +[](pragma::gui::types::WITooltip &elTooltip, const std::string &text) { elTooltip.SetText(text); });
	wiTooltipClassDef.def("GetText", +[](const pragma::gui::types::WITooltip &elTooltip) { return elTooltip.GetText().cpp_str(); });
	guiMod[wiTooltipClassDef];

	auto wiSliderClassDef = luabind::class_<pragma::gui::types::WISlider, luabind::bases<pragma::gui::types::WIProgressBar, pragma::gui::types::WIBase>>("Slider");
	Lua::WISlider::register_class(wiSliderClassDef);
	guiMod[wiSliderClassDef];

	auto wiScrollContainerClassDef = luabind::class_<pragma::gui::types::WIScrollContainer, pragma::gui::types::WIBase>("ScrollContainer");
	wiScrollContainerClassDef.def("SetAutoStickToBottom", &pragma::gui::types::WIScrollContainer::SetAutoStickToBottom);
	wiScrollContainerClassDef.def("ShouldAutoStickToBottom", &pragma::gui::types::WIScrollContainer::ShouldAutoStickToBottom);
	wiScrollContainerClassDef.def("IsContentsWidthFixed", &pragma::gui::types::WIScrollContainer::IsContentsWidthFixed);
	wiScrollContainerClassDef.def("IsContentsHeightFixed", &pragma::gui::types::WIScrollContainer::IsContentsHeightFixed);
	wiScrollContainerClassDef.def("SetContentsWidthFixed", &pragma::gui::types::WIScrollContainer::SetContentsWidthFixed);
	wiScrollContainerClassDef.def("SetContentsHeightFixed", &pragma::gui::types::WIScrollContainer::SetContentsHeightFixed);
	wiScrollContainerClassDef.def("GetVerticalScrollBar", &pragma::gui::types::WIScrollContainer::GetVerticalScrollBar);
	wiScrollContainerClassDef.def("GetHorizontalScrollBar", &pragma::gui::types::WIScrollContainer::GetHorizontalScrollBar);
	wiScrollContainerClassDef.def("SetScrollAmount", &pragma::gui::types::WIScrollContainer::SetScrollAmount);
	wiScrollContainerClassDef.def("SetScrollAmountX", &pragma::gui::types::WIScrollContainer::SetScrollAmountX);
	wiScrollContainerClassDef.def("SetScrollAmountY", &pragma::gui::types::WIScrollContainer::SetScrollAmountY);
	wiScrollContainerClassDef.def("GetWrapperElement", &pragma::gui::types::WIScrollContainer::GetWrapperElement);
	wiScrollContainerClassDef.def("ScrollToElement", &pragma::gui::types::WIScrollContainer::ScrollToElement);
	wiScrollContainerClassDef.def("ScrollToElementX", &pragma::gui::types::WIScrollContainer::ScrollToElementX);
	wiScrollContainerClassDef.def("ScrollToElementY", &pragma::gui::types::WIScrollContainer::ScrollToElementY);
	guiMod[wiScrollContainerClassDef];

	auto wiContainerClassDef = luabind::class_<pragma::gui::types::WIContainer, pragma::gui::types::WIBase>("Container");
	Lua::WIContainer::register_class(wiContainerClassDef);
	guiMod[wiContainerClassDef];

	auto wiTableClassDef = luabind::class_<pragma::gui::types::WITable, luabind::bases<pragma::gui::types::WIContainer, pragma::gui::types::WIBase>>("Table");
	Lua::WITable::register_class(wiTableClassDef);

	auto wiTableRowClassDef = luabind::class_<pragma::gui::types::WITableRow, luabind::bases<pragma::gui::types::WIContainer, pragma::gui::types::WIBase>>("Row");
	Lua::WITableRow::register_class(wiTableRowClassDef);

	auto wiTableCellClassDef = luabind::class_<pragma::gui::types::WITableCell, luabind::bases<pragma::gui::types::WIContainer, pragma::gui::types::WIBase>>("Cell");
	Lua::WITableCell::register_class(wiTableCellClassDef);
	wiTableClassDef.scope[wiTableCellClassDef];
	wiTableClassDef.scope[wiTableRowClassDef];
	guiMod[wiTableClassDef];

	auto wiGridPanelClassDef = luabind::class_<pragma::gui::types::WIGridPanel, luabind::bases<pragma::gui::types::WITable, pragma::gui::types::WIBase>>("GridPanel");
	Lua::WIGridPanel::register_class(wiGridPanelClassDef);
	guiMod[wiGridPanelClassDef];

	auto wiTreeListClassDef = luabind::class_<pragma::gui::types::WITreeList, luabind::bases<pragma::gui::types::WITable, pragma::gui::types::WIBase>>("TreeList");
	Lua::WITreeList::register_class(wiTreeListClassDef);

	auto wiTreeListElementClassDef = luabind::class_<pragma::gui::types::WITreeListElement, luabind::bases<pragma::gui::types::WITableRow, pragma::gui::types::WIBase>>("Element");
	Lua::WITreeListElement::register_class(wiTreeListElementClassDef);
	wiTreeListClassDef.scope[wiTreeListElementClassDef];
	guiMod[wiTreeListClassDef];

	auto wiFrameClassDef = luabind::class_<pragma::gui::types::WIFrame, luabind::bases<pragma::gui::types::WITransformable, pragma::gui::types::WIBase>>("Frame");
	Lua::WIFrame::register_class(wiFrameClassDef);
	guiMod[wiFrameClassDef];

	auto wiTextClassDef = luabind::class_<pragma::gui::types::WIText, pragma::gui::types::WIBase>("Text");
	Lua::WIText::register_class(wiTextClassDef);
	guiMod[wiTextClassDef];

	auto wiTextEntryClassDef = luabind::class_<pragma::gui::types::WITextEntry, pragma::gui::types::WIBase>("TextEntry");
	Lua::WITextEntry::register_class(wiTextEntryClassDef);
	wiTextEntryClassDef.def("GetCaretElement", &pragma::gui::types::WITextEntry::GetCaretElement);
	guiMod[wiTextEntryClassDef];

	auto wiCommandLineEntryClassDef = luabind::class_<pragma::gui::types::WICommandLineEntry, luabind::bases<pragma::gui::types::WITextEntry, pragma::gui::types::WIBase>>("CommandLineEntry");
	wiCommandLineEntryClassDef.def("SetAutoCompleteEntryLimit", &pragma::gui::types::WICommandLineEntry::SetAutoCompleteEntryLimit);
	wiCommandLineEntryClassDef.def("GetAutoCompleteEntryLimit", &pragma::gui::types::WICommandLineEntry::GetAutoCompleteEntryLimit);
	guiMod[wiCommandLineEntryClassDef];

	auto wiOutlinedRectClassDef = luabind::class_<pragma::gui::types::WIOutlinedRect, pragma::gui::types::WIBase>("OutlinedRect");
	Lua::WIOutlinedRect::register_class(wiOutlinedRectClassDef);

	auto wiLineClassDef = luabind::class_<pragma::gui::types::WILine, pragma::gui::types::WIBase>("Line");
	Lua::WILine::register_class(wiLineClassDef);

	auto wiWIContentWrapper = luabind::class_<pragma::gui::types::WIContentWrapper, pragma::gui::types::WIBase>("ContentWrapper");
	wiWIContentWrapper.def("SetPadding", static_cast<void (pragma::gui::types::WIContentWrapper::*)(int32_t, int32_t, int32_t, int32_t)>(&pragma::gui::types::WIContentWrapper::SetPadding));
	wiWIContentWrapper.def("ClearPadding", &pragma::gui::types::WIContentWrapper::ClearPadding);
	wiWIContentWrapper.def(
	  "GetPadding", +[](pragma::gui::types::WIContentWrapper &el) -> std::tuple<int32_t, int32_t, int32_t, int32_t> {
		  auto padding = el.GetPadding();
		  return std::make_tuple(padding.left, padding.right, padding.top, padding.bottom);
	  });
	wiWIContentWrapper.def("SetPaddingLeft", &pragma::gui::types::WIContentWrapper::SetPaddingLeft);
	wiWIContentWrapper.def("SetPaddingRight", &pragma::gui::types::WIContentWrapper::SetPaddingRight);
	wiWIContentWrapper.def("SetPaddingTop", &pragma::gui::types::WIContentWrapper::SetPaddingTop);
	wiWIContentWrapper.def("SetPaddingBottom", &pragma::gui::types::WIContentWrapper::SetPaddingBottom);
	wiWIContentWrapper.def("SetPaddingLeftRight", &pragma::gui::types::WIContentWrapper::SetPaddingLeftRight);
	wiWIContentWrapper.def("SetPaddingTopBottom", &pragma::gui::types::WIContentWrapper::SetPaddingTopBottom);
	guiMod[wiWIContentWrapper];

	auto wiSegmentedRectSegment = luabind::class_<pragma::gui::types::WISegmentedRectSegment, luabind::bases<pragma::gui::types::WITexturedShape, pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("SegmentedRectSegment");
	wiSegmentedRectSegment.def("SetRenderImageOffset", &pragma::gui::types::WISegmentedRectSegment::SetRenderImageOffset);
	wiSegmentedRectSegment.def("SetRenderImageScale", &pragma::gui::types::WISegmentedRectSegment::SetRenderImageScale);
	wiSegmentedRectSegment.def("GetRenderImageOffset", &pragma::gui::types::WISegmentedRectSegment::GetRenderImageOffset);
	wiSegmentedRectSegment.def("GetRenderImageScale", &pragma::gui::types::WISegmentedRectSegment::GetRenderImageScale);
	guiMod[wiSegmentedRectSegment];

	auto wiSegmentedRect = luabind::class_<pragma::gui::types::WISegmentedRect, pragma::gui::types::WIBase>("SegmentedRect");
	wiSegmentedRect.def("SetMaterial", static_cast<void (pragma::gui::types::WISegmentedRect::*)(const std::string &)>(&pragma::gui::types::WISegmentedRect::SetMaterial));
	wiSegmentedRect.def("SetMaterial", static_cast<void (pragma::gui::types::WISegmentedRect::*)(pragma::material::Material &)>(&pragma::gui::types::WISegmentedRect::SetMaterial));
	wiSegmentedRect.def("GetMaterial", &pragma::gui::types::WISegmentedRect::GetMaterial);
	wiSegmentedRect.def("GetSegmentSize", static_cast<std::pair<int32_t, int32_t> (pragma::gui::types::WISegmentedRect::*)(pragma::gui::types::WISegmentedRect::Segment) const>(&pragma::gui::types::WISegmentedRect::GetSegmentSize));
	wiSegmentedRect.def("GetSegmentOffset", static_cast<std::pair<int32_t, int32_t> (pragma::gui::types::WISegmentedRect::*)(pragma::gui::types::WISegmentedRect::Segment) const>(&pragma::gui::types::WISegmentedRect::GetSegmentSize));
	wiSegmentedRect.add_static_constant("SEGMENT_TOP_LEFT_CORNER", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::TopLeftCorner));
	wiSegmentedRect.add_static_constant("SEGMENT_TOP_RIGHT_CORNER", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::TopRightCorner));
	wiSegmentedRect.add_static_constant("SEGMENT_BOTTOM_LEFT_CORNER", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::BottomLeftCorner));
	wiSegmentedRect.add_static_constant("SEGMENT_BOTTOM_RIGHT_CORNER", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::BottomRightCorner));
	wiSegmentedRect.add_static_constant("SEGMENT_TOP_EDGE", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::TopEdge));
	wiSegmentedRect.add_static_constant("SEGMENT_BOTTOM_EDGE", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::BottomEdge));
	wiSegmentedRect.add_static_constant("SEGMENT_LEFT_EDGE", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::LeftEdge));
	wiSegmentedRect.add_static_constant("SEGMENT_RIGHT_EDGE", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::RightEdge));
	wiSegmentedRect.add_static_constant("SEGMENT_CENTER", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::Center));
	wiSegmentedRect.add_static_constant("SEGMENT_COUNT", pragma::math::to_integral(pragma::gui::types::WISegmentedRect::Segment::Count));
	guiMod[wiSegmentedRect];

	auto wiNineSliceRect = luabind::class_<pragma::gui::types::WI9SliceRect, luabind::bases<pragma::gui::types::WITexturedShape, pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("NineSliceRect");
	wiNineSliceRect.def("GetSegmentSize", static_cast<std::pair<int32_t, int32_t> (pragma::gui::types::WI9SliceRect::*)(pragma::gui::types::WI9SliceRect::Segment) const>(&pragma::gui::types::WI9SliceRect::GetSegmentSize));
	wiNineSliceRect.def("GetSegmentOffset", static_cast<std::pair<int32_t, int32_t> (pragma::gui::types::WI9SliceRect::*)(pragma::gui::types::WI9SliceRect::Segment) const>(&pragma::gui::types::WI9SliceRect::GetSegmentSize));
	wiNineSliceRect.add_static_constant("SEGMENT_TOP_LEFT_CORNER", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::TopLeftCorner));
	wiNineSliceRect.add_static_constant("SEGMENT_TOP_RIGHT_CORNER", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::TopRightCorner));
	wiNineSliceRect.add_static_constant("SEGMENT_BOTTOM_LEFT_CORNER", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::BottomLeftCorner));
	wiNineSliceRect.add_static_constant("SEGMENT_BOTTOM_RIGHT_CORNER", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::BottomRightCorner));
	wiNineSliceRect.add_static_constant("SEGMENT_TOP_EDGE", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::TopEdge));
	wiNineSliceRect.add_static_constant("SEGMENT_BOTTOM_EDGE", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::BottomEdge));
	wiNineSliceRect.add_static_constant("SEGMENT_LEFT_EDGE", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::LeftEdge));
	wiNineSliceRect.add_static_constant("SEGMENT_RIGHT_EDGE", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::RightEdge));
	wiNineSliceRect.add_static_constant("SEGMENT_CENTER", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::Center));
	wiNineSliceRect.add_static_constant("SEGMENT_COUNT", pragma::math::to_integral(pragma::gui::types::WI9SliceRect::Segment::Count));
	guiMod[wiNineSliceRect];

	auto styledRect = luabind::class_<pragma::gui::types::StyledRect, pragma::gui::types::WIBase>("StyledRect");
	styledRect.add_static_constant("GRADIENT_TYPE_LINEAR", pragma::math::to_integral(pragma::gui::shaders::StyledRect::Style::GradientType::Linear));
	styledRect.add_static_constant("GRADIENT_TYPE_RADIAL", pragma::math::to_integral(pragma::gui::shaders::StyledRect::Style::GradientType::Radial));
	styledRect.def("ClearGradient", &pragma::gui::types::StyledRect::ClearGradient);
	styledRect.def("SetLinearGradient", &pragma::gui::types::StyledRect::SetLinearGradient);
	styledRect.def(
	  "SetGradientStops", +[](pragma::gui::types::StyledRect &rect, std::vector<float> positions, std::vector<Color> colors) {
		  std::vector<pragma::gui::types::StyledRect::ColorStop> stops;
		  auto n = pragma::math::min(positions.size(), colors.size());
		  stops.reserve(n);
		  for(size_t i = 0; i < n; ++i)
			  stops.push_back({colors[i], positions[i]});
		  rect.SetGradientStops(stops);
	  });
	styledRect.def("SetGradientType", &pragma::gui::types::StyledRect::SetGradientType);
	styledRect.def("SetBorderColor", &pragma::gui::types::StyledRect::SetBorderColor);
	styledRect.def("SetCornerRadii", &pragma::gui::types::StyledRect::SetCornerRadii);
	styledRect.def("SetGradientStart", &pragma::gui::types::StyledRect::SetGradientStart);
	styledRect.def("SetGradientEnd", &pragma::gui::types::StyledRect::SetGradientEnd);
	styledRect.def("SetBorderThickness", &pragma::gui::types::StyledRect::SetBorderThickness);
	styledRect.def("GetGradientType", &pragma::gui::types::StyledRect::GetGradientType);
	styledRect.def("GetGradientStops", &pragma::gui::types::StyledRect::GetGradientStops, luabind::copy_policy<0> {});
	styledRect.def("GetBorderColor", &pragma::gui::types::StyledRect::GetBorderColor, luabind::copy_policy<0> {});
	styledRect.def("GetCornerRadii", &pragma::gui::types::StyledRect::GetCornerRadii, luabind::copy_policy<0> {});
	styledRect.def("GetGradientStart", &pragma::gui::types::StyledRect::GetGradientStart, luabind::copy_policy<0> {});
	styledRect.def("GetGradientEnd", &pragma::gui::types::StyledRect::GetGradientEnd, luabind::copy_policy<0> {});
	styledRect.def("GetBorderThickness", &pragma::gui::types::StyledRect::GetBorderThickness);
	guiMod[styledRect];

	auto wiRoundedTexturedRect = luabind::class_<pragma::gui::types::WIRoundedTexturedRect, luabind::bases<pragma::gui::types::WITexturedShape, pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("RoundedTexturedRect");
	Lua::WIRoundedTexturedRect::register_class(wiRoundedTexturedRect);
	guiMod[wiRoundedTexturedRect];

	auto wiScrollBarClassDef = luabind::class_<pragma::gui::types::WIScrollBar, pragma::gui::types::WIBase>("ScrollBar");
	Lua::WIScrollBar::register_class(wiScrollBarClassDef);

	auto wiNumericEntryClassDef = luabind::class_<pragma::gui::types::WINumericEntry, luabind::bases<pragma::gui::types::WITextEntry, pragma::gui::types::WIBase>>("NumericTextEntry");
	Lua::WINumericEntry::register_class(wiNumericEntryClassDef);
	guiMod[wiNumericEntryClassDef];

	auto wiDropDownMenuClassDef = luabind::class_<pragma::gui::types::WIDropDownMenu, pragma::gui::types::WIBase>("DropDownMenu");
	Lua::WIDropDownMenu::register_class(wiDropDownMenuClassDef);
	guiMod[wiDropDownMenuClassDef];

	auto wiRootDef = luabind::class_<pragma::gui::types::WIRoot, pragma::gui::types::WIBase>("Root");
	wiRootDef.def("GetRootCursorPos", &pragma::gui::types::WIRoot::GetCursorPos);
	wiRootDef.def("SetRootCursorPosOverride", &pragma::gui::types::WIRoot::SetCursorPosOverride, luabind::return_self {});
	wiRootDef.def("GetRootCursorPosOverride", &pragma::gui::types::WIRoot::GetCursorPosOverride);
	wiRootDef.def("ClearRootCursorPosOverride", &pragma::gui::types::WIRoot::ClearCursorPosOverride);
	wiRootDef.def("GetAssociatedWindow", static_cast<prosper::Window *(pragma::gui::types::WIRoot::*)()>(&pragma::gui::types::WIRoot::GetWindow));
	guiMod[wiRootDef];

	auto wiConsoleClassDef = luabind::class_<pragma::gui::types::WIConsole, pragma::gui::types::WIBase>("Console");
	wiConsoleClassDef.def("GetCommandLineEntryElement", &pragma::gui::types::WIConsole::GetCommandLineEntryElement);
	wiConsoleClassDef.def("GetTextLogElement", &pragma::gui::types::WIConsole::GetTextLogElement);
	wiConsoleClassDef.def("SetExternallyOwned", &pragma::gui::types::WIConsole::SetExternallyOwned, luabind::return_self {});
	wiConsoleClassDef.def("IsExternallyOwned", &pragma::gui::types::WIConsole::IsExternallyOwned);
	wiConsoleClassDef.def("GetFrame", &pragma::gui::types::WIConsole::GetFrame);
	wiConsoleClassDef.def("GetText", +[](const pragma::gui::types::WIConsole &console) { return console.GetText().cpp_str(); });
	wiConsoleClassDef.def("SetText", &pragma::gui::types::WIConsole::SetText, luabind::return_self {});
	wiConsoleClassDef.def("AppendText", &pragma::gui::types::WIConsole::AppendText);
	wiConsoleClassDef.def("Clear", &pragma::gui::types::WIConsole::Clear);
	wiConsoleClassDef.def("SetPollConsoleOutput", &pragma::gui::types::WIConsole::SetPollConsoleOutput);
	wiConsoleClassDef.def("IsPollingConsoleOutput", &pragma::gui::types::WIConsole::IsPollingConsoleOutput);
	wiConsoleClassDef.def("SetMaxLogLineCount", &pragma::gui::types::WIConsole::SetMaxLogLineCount, luabind::return_self {});
	wiConsoleClassDef.def("GetMaxLogLineCount", &pragma::gui::types::WIConsole::GetMaxLogLineCount);
	guiMod[wiConsoleClassDef];

	auto wiRoundedRectClassDef = luabind::class_<pragma::gui::types::WIRoundedRect, luabind::bases<pragma::gui::types::WIShape, pragma::gui::types::WIBase>>("RoundedRect");
	Lua::WIRoundedRect::register_class(wiRoundedRectClassDef);
	guiMod[wiRoundedRectClassDef];

	auto flexBoxDef = luabind::class_<pragma::gui::types::FlexBox, pragma::gui::types::WIBase>("FlexBox");
	flexBoxDef.add_static_constant("FLEX_DIRECTION_HORIZONTAL", pragma::math::to_integral(pragma::gui::types::FlexDirection::Horizontal));
	flexBoxDef.add_static_constant("FLEX_DIRECTION_VERTICAL", pragma::math::to_integral(pragma::gui::types::FlexDirection::Vertical));

	flexBoxDef.add_static_constant("FLEX_ALIGN_START", pragma::math::to_integral(pragma::gui::types::FlexAlign::Start));
	flexBoxDef.add_static_constant("FLEX_ALIGN_CENTER", pragma::math::to_integral(pragma::gui::types::FlexAlign::Center));
	flexBoxDef.add_static_constant("FLEX_ALIGN_END", pragma::math::to_integral(pragma::gui::types::FlexAlign::End));
	flexBoxDef.add_static_constant("FLEX_ALIGN_STRETCH", pragma::math::to_integral(pragma::gui::types::FlexAlign::Stretch));

	flexBoxDef.add_static_constant("FLEX_JUSTIFY_START", pragma::math::to_integral(pragma::gui::types::FlexJustify::Start));
	flexBoxDef.add_static_constant("FLEX_JUSTIFY_CENTER", pragma::math::to_integral(pragma::gui::types::FlexJustify::Center));
	flexBoxDef.add_static_constant("FLEX_JUSTIFY_END", pragma::math::to_integral(pragma::gui::types::FlexJustify::End));
	flexBoxDef.add_static_constant("FLEX_JUSTIFY_SPACE_BETWEEN", pragma::math::to_integral(pragma::gui::types::FlexJustify::SpaceBetween));
	flexBoxDef.add_static_constant("FLEX_JUSTIFY_SPACE_EVENLY", pragma::math::to_integral(pragma::gui::types::FlexJustify::SpaceEvenly));

	flexBoxDef.def("SetAlignItems", &pragma::gui::types::FlexBox::SetAlignItems, luabind::return_self {});
	flexBoxDef.def("GetAlignItems", &pragma::gui::types::FlexBox::GetAlignItems);
	flexBoxDef.def("SetJustifyContent", &pragma::gui::types::FlexBox::SetJustifyContent, luabind::return_self {});
	flexBoxDef.def("GetJustifyContent", &pragma::gui::types::FlexBox::GetJustifyContent);
	flexBoxDef.def("SetSpacing", &pragma::gui::types::FlexBox::SetSpacing, luabind::return_self {});
	flexBoxDef.def("GetSpacing", &pragma::gui::types::FlexBox::GetSpacing);
	flexBoxDef.def("SetPadding", static_cast<void (pragma::gui::types::FlexBox::*)(int32_t, int32_t, int32_t, int32_t)>(&pragma::gui::types::FlexBox::SetPadding), luabind::return_self {});
	flexBoxDef.def(
	  "GetPadding", +[](pragma::gui::types::FlexBox &flexBox) {
		  auto padding = flexBox.GetPadding();
		  return std::tuple<int32_t, int32_t, int32_t, int32_t> {padding.left, padding.top, padding.right, padding.bottom};
	  });

	flexBoxDef.def("SetChildMargin", &pragma::gui::types::FlexBox::SetChildMargin, luabind::return_self {});
	flexBoxDef.def(
	  "GetChildMargin", +[](pragma::gui::types::FlexBox &flexBox, pragma::gui::types::WIBase &el) {
		  auto margin = flexBox.GetChildMargin(el);
		  return std::tuple<int32_t, int32_t, int32_t, int32_t> {margin.left, margin.top, margin.right, margin.bottom};
	  });

	flexBoxDef.def("SetChildFlex", &pragma::gui::types::FlexBox::SetChildFlex, luabind::return_self {});
	flexBoxDef.def("GetChildFlex", &pragma::gui::types::FlexBox::GetChildFlex);

	flexBoxDef.def("SetFixedWidth", &pragma::gui::types::FlexBox::SetFixedWidth, luabind::return_self {});
	flexBoxDef.def("SetFixedHeight", &pragma::gui::types::FlexBox::SetFixedHeight, luabind::return_self {});
	flexBoxDef.def("SetFixedSize", &pragma::gui::types::FlexBox::SetFixedSize, luabind::return_self {});
	flexBoxDef.def("SetAutoSizeActivated", &pragma::gui::types::FlexBox::SetAutoSizeActivated, luabind::return_self {});
	flexBoxDef.def("SetAutoSizeActivated", +[](pragma::gui::types::FlexBox &flexBox, bool activated) { flexBox.SetAutoSizeActivated(activated); }, luabind::return_self {});

	flexBoxDef.def("SetFlexDirection", &pragma::gui::types::FlexBox::SetFlexDirection, luabind::return_self {});
	flexBoxDef.def("GetFlexDirection", &pragma::gui::types::FlexBox::GetFlexDirection);
	flexBoxDef.def("IsHorizontalBox", &pragma::gui::types::FlexBox::IsHorizontalBox);
	flexBoxDef.def("IsVerticalBox", &pragma::gui::types::FlexBox::IsVerticalBox);
	flexBoxDef.def("HasAlignedAnchor", static_cast<bool (pragma::gui::types::FlexBox::*)(pragma::gui::types::WIBase *, pragma::gui::types::FlexDirection) const>(&pragma::gui::types::FlexBox::HasAlignedAnchor));
	flexBoxDef.def("HasAlignedAnchor", static_cast<bool (pragma::gui::types::FlexBox::*)(pragma::gui::types::WIBase *) const>(&pragma::gui::types::FlexBox::HasAlignedAnchor));
	guiMod[flexBoxDef];

	guiMod[wiOutlinedRectClassDef];
	guiMod[wiLineClassDef];
	guiMod[wiScrollBarClassDef];
}

void pragma::ClientState::RegisterSharedLuaLibraries(Lua::Interface &lua, bool bGUI)
{
	register_gui(lua);

	auto inputMod = luabind::module(lua.GetState(), "input");
	inputMod[(luabind::def(
	            "get_mouse_button_state", +[](platform::MouseButton mouseButton) -> platform::KeyState { return get_cengine()->GetWindow()->GetMouseButtonState(mouseButton); }),
	  luabind::def(
	    "get_key_state", +[](platform::Key key) -> platform::KeyState { return get_cengine()->GetWindow()->GetKeyState(key); }),
	  luabind::def(
	    "get_cursor_pos", +[]() -> Vector2 { return get_cengine()->GetWindow()->GetCursorPos(); }),
	  luabind::def(
	    "set_cursor_pos", +[](const Vector2 &pos) -> bool { return get_cengine()->GetWindow()->SetCursorPos(pos); }),
	  luabind::def(
	    "is_ctrl_key_down", +[]() -> bool { return get_cengine()->GetWindow()->GetKeyState(platform::Key::LeftControl) != platform::KeyState::Release || get_cengine()->GetWindow()->GetKeyState(platform::Key::RightControl) != platform::KeyState::Release; }),
	  luabind::def(
	    "is_alt_key_down", +[]() -> bool { return get_cengine()->GetWindow()->GetKeyState(platform::Key::LeftAlt) != platform::KeyState::Release || get_cengine()->GetWindow()->GetKeyState(platform::Key::RightAlt) != platform::KeyState::Release; }),
	  luabind::def(
	    "is_shift_key_down", +[]() -> bool { return get_cengine()->GetWindow()->GetKeyState(platform::Key::LeftShift) != platform::KeyState::Release || get_cengine()->GetWindow()->GetKeyState(platform::Key::RightShift) != platform::KeyState::Release; }),
	  luabind::def(
	    "center_cursor",
	    +[]() {
		    auto *window = gui::WGUI::GetInstance().FindFocusedWindow();
		    if(!window)
			    window = &get_cengine()->GetWindow();
		    if(!window || !window->IsValid())
			    return;
		    auto windowSize = (*window)->GetSize();
		    (*window)->SetCursorPos(windowSize / 2);
	    }),
	  luabind::def(
	    "get_controller_count", +[]() -> uint32_t { return platform::get_joysticks().size(); }),
	  luabind::def("get_controller_name", &platform::get_joystick_name), luabind::def("get_controller_axes", &platform::get_joystick_axes), luabind::def("get_controller_buttons", &platform::get_joystick_buttons),
	  luabind::def(
	    "key_to_string",
	    +[](short key) -> std::optional<std::string> {
		    std::string str;
		    if(!KeyToString(key, &str))
			    return {};
		    return str;
	    }),
	  luabind::def(
	    "key_to_text",
	    +[](short key) -> std::optional<std::string> {
		    std::string str;
		    if(!KeyToText(key, &str))
			    return {};
		    return str;
	    }),
	  luabind::def(
	    "string_to_key",
	    +[](const std::string &str) -> std::optional<short> {
		    short c;
		    if(!StringToKey(str, &c))
			    return {};
		    return c;
	    }),
	  luabind::def("get_mapped_keys", &get_mapped_keys), luabind::def("get_mapped_keys", &get_mapped_keys, luabind::default_parameter_policy<2, std::numeric_limits<uint32_t>::max()> {}),
	  luabind::def(
	    "add_callback",
	    +[](const std::string &identifier, const Lua::func<void> &f) -> CallbackHandle {
		    auto &inputHandler = get_cgame()->GetInputCallbackHandler();
		    return inputHandler.AddLuaCallback(identifier, f);
	    }),
	  luabind::def(
	    "add_event_listener",
	    +[](const std::string &identifier, const Lua::func<void> &f) -> CallbackHandle {
		    auto &inputHandler = get_cgame()->GetInputCallbackHandler();
		    return inputHandler.AddLuaCallback(identifier, f);
	    }),
	  luabind::def(
	    "add_input_binding_layer", +[](CEngine &en, std::shared_ptr<InputBindingLayer> &layer) { en.AddInputBindingLayer(layer); }),
	  luabind::def("get_input_binding_layers", static_cast<std::vector<std::shared_ptr<InputBindingLayer>> (CEngine::*)()>(&CEngine::GetInputBindingLayers)),
	  luabind::def("get_input_binding_layer", static_cast<std::shared_ptr<InputBindingLayer> (CEngine::*)(const std::string &)>(&CEngine::GetInputBindingLayer)), luabind::def("remove_input_binding_layer", &CEngine::RemoveInputBindingLayer),
	  luabind::def("get_core_input_binding_layers", static_cast<std::shared_ptr<InputBindingLayer> (CEngine::*)()>(&CEngine::GetCoreInputBindingLayer)), luabind::def("update_effective_input_bindings", &CEngine::SetInputBindingsDirty),
	  luabind::def("get_effective_input_binding_layer", &CEngine::GetEffectiveInputBindingLayer),
	  luabind::def(
	    "set_binding_layer_enabled",
	    +[](CEngine &en, const std::string &layerName, bool enabled) {
		    auto layer = en.GetInputBindingLayer(layerName);
		    if(!layer)
			    return;
		    layer->enabled = enabled;
	    }),
	  luabind::def(
	    "is_binding_layer_enabled", +[](CEngine &en, const std::string &layerName) -> std::optional<bool> {
		    auto layer = en.GetInputBindingLayer(layerName);
		    if(!layer)
			    return {};
		    return layer->enabled;
	    }))];

	auto soundMod = luabind::module(lua.GetState(), "sound");
	Lua::sound::register_library(soundMod);
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxEaxReverbProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxChorusProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxDistortionProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxEchoProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxFlangerProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxFrequencyShifterProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxVocalMorpherProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxPitchShifterProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxRingModulatorProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxAutoWahProperties &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxCompressor &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("register_aux_effect", static_cast<audio::PEffect (*)(const std::string &, const audio::EfxEqualizer &)>(&Lua::sound::register_aux_effect))];
	soundMod[luabind::def("get_aux_effect", &Lua::sound::get_aux_effect)];
	soundMod[luabind::def("set_distance_model", &Lua::sound::set_distance_model)];
	soundMod[luabind::def("get_distance_model", &Lua::sound::get_distance_model)];
	soundMod[luabind::def("is_supported", &Lua::sound::is_supported)];
	soundMod[luabind::def("get_doppler_factor", &Lua::sound::get_doppler_factor)];
	soundMod[luabind::def("set_doppler_factor", &Lua::sound::set_doppler_factor)];
	soundMod[luabind::def("get_speed_of_sound", &Lua::sound::get_speed_of_sound)];
	soundMod[luabind::def("set_speed_of_sound", &Lua::sound::set_speed_of_sound)];
	soundMod[luabind::def("get_device_name", &Lua::sound::get_device_name)];
	soundMod[luabind::def("add_global_effect", static_cast<bool (*)(const std::string &)>(&Lua::sound::add_global_effect))];
	soundMod[luabind::def("add_global_effect", static_cast<bool (*)(const std::string &, audio::ISoundSystem::GlobalEffectFlag, const audio::EffectParams &)>(&Lua::sound::add_global_effect))];
	soundMod[luabind::def("remove_global_effect", &Lua::sound::remove_global_effect)];
	soundMod[luabind::def("set_global_effect_parameters", &Lua::sound::set_global_effect_parameters)];
	soundMod[luabind::def(
	  "get_duration", +[](const std::string &path) -> std::optional<float> {
		  auto absPath = pragma::asset::find_file(path, asset::Type::Sound);
		  if(absPath.has_value() == false)
			  return {};
		  float duration;
		  auto success = audio::util::get_duration(std::string {pragma::asset::get_asset_root_directory(asset::Type::Sound)} + "/" + *absPath, duration);
		  if(!success)
			  return {};
		  return duration;
	  })];

	Lua::RegisterLibraryEnums(lua.GetState(), "sound",
	  {{"GLOBAL_EFFECT_FLAG_NONE", math::to_integral(audio::ISoundSystem::GlobalEffectFlag::None)}, {"GLOBAL_EFFECT_FLAG_BIT_RELATIVE", math::to_integral(audio::ISoundSystem::GlobalEffectFlag::RelativeSounds)},
	    {"GLOBAL_EFFECT_FLAG_BIT_WORLD", math::to_integral(audio::ISoundSystem::GlobalEffectFlag::WorldSounds)}, {"GLOBAL_EFFECT_FLAG_ALL", math::to_integral(audio::ISoundSystem::GlobalEffectFlag::All)},

	    {"DISTANCE_MODEL_NONE", math::to_integral(audio::DistanceModel::None)}, {"DISTANCE_MODEL_INVERSE_CLAMPED", math::to_integral(audio::DistanceModel::InverseClamped)}, {"DISTANCE_MODEL_LINEAR_CLAMPED", math::to_integral(audio::DistanceModel::LinearClamped)},
	    {"DISTANCE_MODEL_EXPONENT_CLAMPED", math::to_integral(audio::DistanceModel::ExponentClamped)}, {"DISTANCE_MODEL_INVERSE", math::to_integral(audio::DistanceModel::Inverse)}, {"DISTANCE_MODEL_LINEAR", math::to_integral(audio::DistanceModel::Linear)},
	    {"DISTANCE_MODEL_EXPONENT", math::to_integral(audio::DistanceModel::Exponent)}});
	Lua::sound::register_enums(lua.GetState());

	auto defInLay = luabind::class_<InputBindingLayer>("InputBindingLayer");
	defInLay.def_readwrite("identifier", &InputBindingLayer::identifier);
	defInLay.def_readwrite("priority", &InputBindingLayer::priority);
	defInLay.def_readwrite("enabled", &InputBindingLayer::enabled);
	defInLay.scope[(luabind::def(
	                  "load",
	                  +[](lua::State *l, const udm::AssetData &data) -> Lua::var<bool, std::vector<std::shared_ptr<InputBindingLayer>>> {
		                  std::vector<std::shared_ptr<InputBindingLayer>> layers;
		                  std::string err;
		                  if(!InputBindingLayer::Load(data, layers, err))
			                  return luabind::object {l, false};
		                  return luabind::object {l, layers};
	                  }),
	  luabind::def(
	    "save", +[](lua::State *l, const udm::AssetData &data, const std::vector<std::shared_ptr<InputBindingLayer>> &layers) {
		    std::string err;
		    return InputBindingLayer::Save(layers, data, err);
	    }))];
	defInLay.def("ClearKeyMappings", &InputBindingLayer::ClearKeyMappings);
	defInLay.def("ClearLuaKeyMappings", &InputBindingLayer::ClearLuaKeyMappings);
	defInLay.def(
	  "BindKey", +[](InputBindingLayer &layer, const std::string &key, const std::string &cmd) {
		  short c;
		  if(!StringToKey(key, &c))
			  return;
		  layer.MapKey(c, cmd);
		  return;
	  });
	defInLay.def(
	  "BindKey", +[](InputBindingLayer &layer, const std::string &key, luabind::object function) {
		  Lua::CheckType(function, Lua::Type::Function);
		  short c;
		  if(!StringToKey(key, &c))
			  return;
		  layer.MapKey(c, function);
	  });
	defInLay.def(
	  "UnbindKey", +[](InputBindingLayer &layer, const std::string &key) {
		  short c;
		  if(!StringToKey(key, &c))
			  return;
		  layer.UnmapKey(c);
	  });
	defInLay.def(
	  "FindBoundKeys", +[](const InputBindingLayer &layer, const std::string &cmd) -> std::vector<std::string> {
		  std::vector<std::string> boundKeys;
		  for(auto &pair : layer.GetKeyMappings()) {
			  if(pair.second.GetType() != KeyBind::Type::Regular)
				  continue;
			  if(string::compare(pair.second.GetBind(), cmd) == false)
				  continue;
			  std::string str;
			  if(!KeyToString(pair.first, &str))
				  continue;
			  boundKeys.push_back(str);
		  }
		  return boundKeys;
	  });
	inputMod[defInLay];
	pragma::LuaCore::define_custom_constructor<InputBindingLayer,
	  +[](const std::string &name) -> std::shared_ptr<InputBindingLayer> {
		  auto layer = create_input_binding_layer();
		  layer->identifier = name;
		  return layer;
	  },
	  const std::string &>(lua.GetState());

	scripting::lua_core::bindings::register_audio(lua.GetState());

	RegisterVulkanLuaInterface(lua);
}
