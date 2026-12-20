// SPDX-FileCopyrightText: (c) 2019 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

module pragma.client;

import :gui.scroll_container;

import pragma.gui;

pragma::gui::types::WIScrollContainer::WIScrollContainer() : WIBase() { SetScrollInputEnabled(true); }

pragma::gui::types::WIScrollContainer::~WIScrollContainer()
{
	std::unordered_map<WIBase *, std::vector<CallbackHandle>>::iterator it;
	for(it = m_childCallbackHandles.begin(); it != m_childCallbackHandles.end(); it++) {
		std::vector<CallbackHandle> &handles = it->second;
		std::vector<CallbackHandle>::iterator itCb;
		for(itCb = handles.begin(); itCb != handles.end(); itCb++) {
			CallbackHandle &hCallback = *itCb;
			if(hCallback.IsValid())
				hCallback.Remove();
		}
	}
}

void pragma::gui::types::WIScrollContainer::SizeToContents(bool x, bool y, ChangeSource changeSource)
{
	if(m_contentsWrapper.IsValid() == false)
		return;
	m_contentsWrapper->SizeToContents(x, y, changeSource);
	auto sz = m_contentsWrapper.get()->GetSize();
	if(x && y)
		SetSize(sz.x, sz.y, changeSource);
	else if(x)
		SetWidth(sz.x, false, changeSource);
	else if(y)
		SetHeight(sz.y, false, changeSource);
}

int pragma::gui::types::WIScrollContainer::GetContentWidth() { return GetWidth() - GetScrollBarWidthV(); }
int pragma::gui::types::WIScrollContainer::GetContentHeight() { return GetHeight() - GetScrollBarHeightH(); }

Vector2i pragma::gui::types::WIScrollContainer::GetContentSize()
{
	if(!m_contentsWrapper.IsValid())
		return Vector2i(0, 0);
	return Vector2i(GetContentWidth(), GetContentHeight());
}

pragma::gui::types::WIBase *pragma::gui::types::WIScrollContainer::GetWrapperElement() { return m_contentsWrapper.get(); }
void pragma::gui::types::WIScrollContainer::ScrollToElement(WIBase &el)
{
	ScrollToElementX(el);
	ScrollToElementY(el);
}
void pragma::gui::types::WIScrollContainer::ScrollToElementX(WIBase &el)
{
	auto *elWrapper = GetWrapperElement();
	auto *scrlBar = GetHorizontalScrollBar();
	if(!elWrapper || !scrlBar)
		return;
	auto offset = el.GetAbsolutePos().x - elWrapper->GetAbsolutePos().x;
	offset -= (GetWidth() + el.GetWidth()) / 2;
	scrlBar->SetScrollOffset(offset);
}
void pragma::gui::types::WIScrollContainer::ScrollToElementY(WIBase &el)
{
	auto *elWrapper = GetWrapperElement();
	auto *scrlBar = GetVerticalScrollBar();
	if(!elWrapper || !scrlBar)
		return;
	auto offset = el.GetAbsolutePos().y - elWrapper->GetAbsolutePos().y;
	offset -= (GetHeight() + el.GetHeight()) / 2;
	scrlBar->SetScrollOffset(offset);
}

void pragma::gui::types::WIScrollContainer::SetAutoStickToBottom(bool autoStick) { math::set_flag(m_scFlags, StateFlags::AutoStickToBottom, autoStick); }
bool pragma::gui::types::WIScrollContainer::ShouldAutoStickToBottom() const { return math::is_flag_set(m_scFlags, StateFlags::AutoStickToBottom); }

void pragma::gui::types::WIScrollContainer::SetContentsWidthFixed(bool fixed)
{
	math::set_flag(m_scFlags, StateFlags::ContentsWidthFixed, fixed);
	UpdateFixedSizeStyles();
}
void pragma::gui::types::WIScrollContainer::SetContentsHeightFixed(bool fixed)
{
	math::set_flag(m_scFlags, StateFlags::ContentsHeightFixed, fixed);
	UpdateFixedSizeStyles();
}
bool pragma::gui::types::WIScrollContainer::IsContentsWidthFixed() const { return math::is_flag_set(m_scFlags, StateFlags::ContentsWidthFixed); }
bool pragma::gui::types::WIScrollContainer::IsContentsHeightFixed() const { return math::is_flag_set(m_scFlags, StateFlags::ContentsHeightFixed); }

void pragma::gui::types::WIScrollContainer::UpdateFixedSizeStyles()
{
	if(!m_contentsWrapper.IsValid())
		return;
	constexpr std::string_view fixedWidth = "viewport__content-area--fixed-width";
	if(IsContentsWidthFixed())
		m_contentsWrapper->AddStyleClass(fixedWidth);
	else
		m_contentsWrapper->RemoveStyleClass(fixedWidth);

	constexpr std::string_view fixedHeight = "viewport__content-area--fixed-height";
	if(IsContentsHeightFixed())
		m_contentsWrapper->AddStyleClass(fixedHeight);
	else
		m_contentsWrapper->RemoveStyleClass(fixedHeight);
}

int pragma::gui::types::WIScrollContainer::GetScrollBarWidthV()
{
	if(IsScrollBarOverlay() || !m_hScrollBarV.IsValid() || !m_hScrollBarV->IsVisible())
		return 0;
	return m_hScrollBarV->GetWidth();
}
int pragma::gui::types::WIScrollContainer::GetScrollBarHeightH()
{
	if(IsScrollBarOverlay() || !m_hScrollBarH.IsValid() || !m_hScrollBarH->IsVisible())
		return 0;
	return m_hScrollBarH->GetHeight();
}

void pragma::gui::types::WIScrollContainer::OnHScrollOffsetChanged(unsigned int offset)
{
	if(!m_contentsWrapper.IsValid() || offset == CUInt32(m_lastOffset.x))
		return;
	WIBase *pWrapper = m_contentsWrapper.get();
	pWrapper->SetX(pWrapper->GetX() - (offset - m_lastOffset.x));
	m_lastOffset.x = offset;
}
void pragma::gui::types::WIScrollContainer::OnVScrollOffsetChanged(unsigned int offset)
{
	if(!m_contentsWrapper.IsValid() || offset == CUInt32(m_lastOffset.y))
		return;
	WIBase *pWrapper = m_contentsWrapper.get();
	pWrapper->SetY(pWrapper->GetY() - (offset - m_lastOffset.y));
	m_lastOffset.y = offset;
}

void pragma::gui::types::WIScrollContainer::Initialize()
{
	WIBase::Initialize();

	auto vcontents = GetSystem().CreateVBox(this);
	vcontents->AddStyleClass("scroll-container__outer-flexbox");
	m_hOuterFlexBox = vcontents->GetHandle();
	auto hcontents = GetSystem().CreateHBox(vcontents);
	hcontents->AddStyleClass("scroll-container__inner-flexbox");
	m_hInnerFlexBox = hcontents->GetHandle();

	m_hOverlay = CreateChild<WIBase>();
	m_hOverlay->AddStyleClass("scroll-container__overlay");

	m_contentsWindow = hcontents->CreateChild<WIBase>();
	WIBase *pWrapper = m_contentsWindow.get();
	pWrapper->AddStyleClass("scroll-container__content-window");

	m_contentsWrapper = m_contentsWindow->CreateChild<WIBase>();
	m_contentsWrapper->SetAutoSizeToContents(true);
	m_contentsWrapper->AddStyleClass("scroll-container__content-area");

	auto hThis = GetHandle();

	m_hScrollBarV = hcontents->CreateChild<WIScrollBar>();
	WIScrollBar *pScrollBarV = m_hScrollBarV.get<WIScrollBar>();
	pScrollBarV->SetVisible(false);
	pScrollBarV->SetHorizontal(false);
	pScrollBarV->AddStyleClass("scrollbar--vertical");
	pScrollBarV->AddCallback("OnScrollOffsetChanged", FunctionCallback<void, unsigned int>::Create([this, hThis](unsigned int offset) {
		if(!hThis.IsValid())
			return;
		OnVScrollOffsetChanged(offset);
	}));

	m_hScrollBarH = vcontents->CreateChild<WIScrollBar>();
	WIScrollBar *pScrollBarH = m_hScrollBarH.get<WIScrollBar>();
	pScrollBarH->SetVisible(false);
	pScrollBarH->SetHorizontal(true);
	pScrollBarH->AddStyleClass("scrollbar--horizontal");
	pScrollBarH->AddCallback("OnScrollOffsetChanged", FunctionCallback<void, unsigned int>::Create([this, hThis](unsigned int offset) {
		if(!hThis.IsValid())
			return;
		OnHScrollOffsetChanged(offset);
	}));

	pWrapper->AddCallback("OnChildAdded", FunctionCallback<void, WIBase *>::Create([this, hThis](WIBase *el) {
		if(!hThis.IsValid())
			return;
		OnWrapperChildAdded(el);
	}));
	pWrapper->AddCallback("OnChildRemoved", FunctionCallback<void, WIBase *>::Create([this, hThis](WIBase *el) {
		if(!hThis.IsValid())
			return;
		OnWrapperChildRemoved(el);
	}));

	auto scheduleUpdate = FunctionCallback<>::Create([this, hThis]() {
		if(hThis.IsValid())
			ScheduleUpdate();
	});
	m_contentsWindow->AddCallback("OnSizeChanged", scheduleUpdate);
	m_contentsWrapper->AddCallback("OnSizeChanged", scheduleUpdate);

	ApplyScrollBarMode();
}
void pragma::gui::types::WIScrollContainer::SetScrollBarMode(ScrollBarMode mode)
{
	if(mode == m_scrollBarMode)
		return;
	m_scrollBarMode = mode;
	ApplyScrollBarMode();
}
void pragma::gui::types::WIScrollContainer::SetScrollBarAutoHide(bool autoHide)
{
	m_autoHide = autoHide;
	ScheduleUpdate();
}
void pragma::gui::types::WIScrollContainer::ApplyScrollBarMode()
{
	auto *barV = GetVerticalScrollBar();
	auto *barH = GetHorizontalScrollBar();
	if(!barV || !barH)
		return;
	auto overlay = IsScrollBarOverlay();
	barV->SetOverlay(overlay);
	barH->SetOverlay(overlay);
	barV->SetParent(overlay ? m_hOverlay.get() : m_hInnerFlexBox.get());
	barH->SetParent(overlay ? m_hOverlay.get() : m_hOuterFlexBox.get());
	UpdateScrollBarReveal();
	ScheduleUpdate();
}
void pragma::gui::types::WIScrollContainer::UpdateScrollBars(const Vector2i &content)
{
	auto *barH = GetHorizontalScrollBar();
	auto *barV = GetVerticalScrollBar();
	if(!barH || !barV)
		return;
	auto size = GetSize();
	auto thicknessV = barV->GetWidth();
	auto thicknessH = barH->GetHeight();
	auto overlay = IsScrollBarOverlay();
	// Overlay bars float above content (i.e. don't need actual space)
	auto reservedV = overlay ? 0 : thicknessV;
	auto reservedH = overlay ? 0 : thicknessH;
	auto fixedW = IsContentsWidthFixed();
	auto fixedH = IsContentsHeightFixed();

	auto needH = false, needV = false;
	for(auto i = 0; i < 2; ++i) {
		needH = !fixedW && content.x > size.x - (needV ? reservedV : 0);
		needV = !fixedH && content.y > size.y - (needH ? reservedH : 0);
	}

	barH->SetVisible(needH);
	barV->SetVisible(needV);
	if(overlay)
		UpdateOverlayLayout(size, needH, needV);

	Vector2i viewport {size.x - (needV ? reservedV : 0), size.y - (needH ? reservedH : 0)};
	auto contentW = fixedW ? viewport.x : content.x;
	auto contentH = fixedH ? viewport.y : content.y;

	barH->SetScrollAmount(m_scrollAmountX);
	barH->SetUp(viewport.x, contentW);
	auto showH = needH && !barH->IsSelfVisible();
	auto showV = needV && !barV->IsSelfVisible();
	if(showH || !needH)
		barH->SetScrollOffset(0);

	auto atBottom = barV->GetBottomScrollOffset() == barV->GetElementCount();
	barV->SetScrollAmount(m_scrollAmountY);
	barV->SetUp(viewport.y, contentH);
	if(showV || !needV)
		barV->SetScrollOffset(0);
	if(needV && atBottom && ShouldAutoStickToBottom())
		ScrollToBottom();

	if(overlay && m_autoHide && (needH || needV))
		EnableThinking();
	else
		DisableThinking();
	UpdateScrollBarReveal();
}
void pragma::gui::types::WIScrollContainer::UpdateOverlayLayout(const Vector2i &size, bool needH, bool needV)
{
	auto *barV = GetVerticalScrollBar();
	auto *barH = GetHorizontalScrollBar();
	auto tV = barV->GetWidth();
	auto tH = barH->GetHeight();
	barV->SetPos(size.x - tV, 0);
	barV->SetHeight(size.y - (needH ? tH : 0));
	barH->SetPos(0, size.y - tH);
	barH->SetWidth(size.x - (needV ? tV : 0));
}

bool pragma::gui::types::WIScrollContainer::IsCursorOverContainer()
{
	int x, y;
	WGUI::GetInstance().GetMousePos(x, y);
	auto pos = GetAbsolutePos();
	auto size = GetSize();
	return x >= pos.x && y >= pos.y && x < pos.x + size.x && y < pos.y + size.y;
}

void pragma::gui::types::WIScrollContainer::UpdateScrollBarReveal()
{
	auto *barV = GetVerticalScrollBar();
	auto *barH = GetHorizontalScrollBar();
	if(!barV || !barH)
		return;
	auto reveal = true;
	if(IsScrollBarOverlay() && m_autoHide) {
		auto now = std::chrono::steady_clock::now();
		if(IsCursorOverContainer() || barV->IsDragging() || barH->IsDragging())
			m_lastScrollActivity = now;
		reveal = (now - m_lastScrollActivity) < m_autoHideDelay;
	}
	barV->SetRevealed(reveal);
	barH->SetRevealed(reveal);
}

void pragma::gui::types::WIScrollContainer::RevealScrollBars()
{
	m_lastScrollActivity = std::chrono::steady_clock::now();
	UpdateScrollBarReveal();
}

void pragma::gui::types::WIScrollContainer::Think(const std::shared_ptr<prosper::IPrimaryCommandBuffer> &drawCmd)
{
	WIBase::Think(drawCmd);
	UpdateScrollBarReveal();
}
pragma::util::EventReply pragma::gui::types::WIScrollContainer::ScrollCallback(Vector2 offset, bool offsetAsPixels)
{
	if(WIBase::ScrollCallback(offset, offsetAsPixels) == util::EventReply::Handled)
		return util::EventReply::Handled;
	auto &window = WGUI::GetInstance().GetContext().GetWindow();
	if(m_hScrollBarH.IsValid() && m_hScrollBarV.IsValid()) {
		auto isShiftDown = (window->GetKeyState(platform::Key::LeftShift) != platform::KeyState::Release || window->GetKeyState(platform::Key::RightShift) != platform::KeyState::Release) ? true : false;
		if(isShiftDown || m_hScrollBarV->IsVisible() == false)
			m_hScrollBarH.get<WIScrollBar>()->ScrollCallback(Vector2(0.f, offset.y), offsetAsPixels);
		else
			m_hScrollBarV.get<WIScrollBar>()->ScrollCallback(Vector2(0.f, offset.y), offsetAsPixels);
	}
	else {
		if(m_hScrollBarH.IsValid())
			m_hScrollBarH.get<WIScrollBar>()->ScrollCallback(Vector2(offset.x, 0.f), offsetAsPixels);
		if(m_hScrollBarV.IsValid())
			m_hScrollBarV.get<WIScrollBar>()->ScrollCallback(Vector2(0.f, offset.y), offsetAsPixels);
	}
	return util::EventReply::Handled;
}
pragma::gui::types::WIScrollBar *pragma::gui::types::WIScrollContainer::GetHorizontalScrollBar() { return static_cast<WIScrollBar *>(m_hScrollBarH.get()); }
pragma::gui::types::WIScrollBar *pragma::gui::types::WIScrollContainer::GetVerticalScrollBar() { return static_cast<WIScrollBar *>(m_hScrollBarV.get()); }
void pragma::gui::types::WIScrollContainer::OnSizeChanged(const Vector2i &oldSize, ChangeSource changeSource) { ScheduleUpdate(); }
void pragma::gui::types::WIScrollContainer::OnChildReleased(WIBase *child)
{
	WIScrollContainer *parent = dynamic_cast<WIScrollContainer *>(child->GetParent());
	if(parent == nullptr)
		return;
	parent->OnChildRemoved(child);
}
void pragma::gui::types::WIScrollContainer::OnChildSetSize(WIBase *child)
{
	WIBase *parentWrapper = child->GetParent();
	if(parentWrapper == nullptr)
		return;
	WIScrollContainer *parent = dynamic_cast<WIScrollContainer *>(parentWrapper->GetParent());
	if(parent == nullptr)
		return;
	parent->ScheduleUpdate();
}
void pragma::gui::types::WIScrollContainer::OnWrapperChildAdded(WIBase *child)
{
	if(child->IsBackgroundElement())
		return;
	auto it = m_childCallbackHandles.insert(std::unordered_map<WIBase *, std::vector<CallbackHandle>>::value_type(child, std::vector<CallbackHandle>())).first;
	CallbackHandle hCallbackOnRemove = child->AddCallback("OnRemove", FunctionCallback<>::Create(std::bind(&WIScrollContainer::OnChildReleased, child)));
	it->second.push_back(hCallbackOnRemove);
	CallbackHandle hCallbackSetSize = child->AddCallback("OnSizeChanged", FunctionCallback<>::Create(std::bind(&WIScrollContainer::OnChildSetSize, child)));
	it->second.push_back(hCallbackSetSize);
	ScheduleUpdate();
}
void pragma::gui::types::WIScrollContainer::OnWrapperChildRemoved(WIBase *child)
{
	auto it = m_childCallbackHandles.find(child);
	if(it != m_childCallbackHandles.end()) {
		auto &callbacks = it->second;
		for(auto &cb : callbacks) {
			if(!cb.IsValid())
				continue;
			cb.Remove();
		}
		m_childCallbackHandles.erase(it);
	}
	ScheduleUpdate();
}
void pragma::gui::types::WIScrollContainer::OnChildAdded(WIBase *child)
{
	WIBase::OnChildAdded(child);
	if(m_contentsWrapper.IsValid() && !child->IsBackgroundElement())
		child->SetParent(m_contentsWrapper.get());
}
void pragma::gui::types::WIScrollContainer::OnChildRemoved(WIBase *child) { WIBase::OnChildRemoved(child); }

void pragma::gui::types::WIScrollContainer::ScrollToBottom()
{
	WIScrollBar *pScrollBar = m_hScrollBarV.get<WIScrollBar>();
	if(pScrollBar == nullptr)
		return;
	pScrollBar->SetScrollOffset(pScrollBar->GetElementCount());
}

void pragma::gui::types::WIScrollContainer::SetScrollAmount(int32_t amX, int32_t amY)
{
	SetScrollAmountX(amX);
	SetScrollAmountY(amY);
}
void pragma::gui::types::WIScrollContainer::SetScrollAmountX(int32_t amX)
{
	m_scrollAmountX = amX;
	ScheduleUpdate();
}
void pragma::gui::types::WIScrollContainer::SetScrollAmountY(int32_t amY)
{
	m_scrollAmountY = amY;
	ScheduleUpdate();
}

void pragma::gui::types::WIScrollContainer::DoUpdate()
{
	if(m_contentsWrapper.IsValid()) {
		Vector2i content {0, 0};
		for(auto &hChild : *m_contentsWrapper->GetChildren()) {
			if(!hChild.IsValid() || hChild->IsBackgroundElement())
				continue;
			content.x = std::max(content.x, hChild->GetX() + hChild->GetWidth());
			content.y = std::max(content.y, hChild->GetY() + hChild->GetHeight());
		}
		UpdateScrollBars(content);
	}
	WIBase::DoUpdate();
}
