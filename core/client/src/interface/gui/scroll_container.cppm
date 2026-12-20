// SPDX-FileCopyrightText: (c) 2019 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

module;

#include "util_enum_flags.hpp"

export module pragma.client:gui.scroll_container;

export import pragma.gui;

export namespace pragma::gui::types {
	enum class ScrollBarMode : uint8_t { Inline, Overlay };
	class DLLCLIENT WIScrollContainer : public WIBase {
	  public:
		enum class StateFlags : uint8_t { None = 0u, AutoStickToBottom = 1u, ContentsWidthFixed = AutoStickToBottom << 1u, ContentsHeightFixed = ContentsWidthFixed << 1u };
		WIScrollContainer();
		~WIScrollContainer() override;
		void Initialize() override;
		util::EventReply ScrollCallback(Vector2 offset, bool offsetAsPixels = false) override;
		void SizeToContents(bool x = true, bool y = true, ChangeSource changeSource = ChangeSource::User) override;
		WIScrollBar *GetHorizontalScrollBar();
		WIScrollBar *GetVerticalScrollBar();
		int GetScrollBarWidthV();
		int GetScrollBarHeightH();
		int GetContentWidth();
		int GetContentHeight();
		Vector2i GetContentSize();
		void SetScrollAmount(int32_t amX, int32_t amY);
		void SetScrollAmountX(int32_t amX);
		void SetScrollAmountY(int32_t amY);
		WIBase *GetWrapperElement();
		void ScrollToElement(WIBase &el);
		void ScrollToElementX(WIBase &el);
		void ScrollToElementY(WIBase &el);

		void ScrollToBottom();

		void SetAutoStickToBottom(bool autoStick);
		bool ShouldAutoStickToBottom() const;

		void SetContentsWidthFixed(bool fixed);
		void SetContentsHeightFixed(bool fixed);
		bool IsContentsWidthFixed() const;
		bool IsContentsHeightFixed() const;

		void SetScrollBarMode(ScrollBarMode mode);
		ScrollBarMode GetScrollBarMode() const { return m_scrollBarMode; }
		bool IsScrollBarOverlay() const { return m_scrollBarMode == ScrollBarMode::Overlay; }
		void SetScrollBarAutoHide(bool autoHide);
		void RevealScrollBars();
		static void SetDefaultScrollBarMode(ScrollBarMode mode) { s_defaultScrollBarMode = mode; }
	  protected:
		void DoUpdate() override;
		void OnSizeChanged(const Vector2i &oldSize, ChangeSource changeSource) override;
		void UpdateScrollBars(const Vector2i &content);
		void Think(const std::shared_ptr<prosper::IPrimaryCommandBuffer> &drawCmd) override;
		StateFlags m_scFlags = StateFlags::None;
		WIHandle m_hScrollBarH = {};
		WIHandle m_hScrollBarV = {};
		WIHandle m_contentsWindow = {};
		WIHandle m_contentsWrapper = {};
		Vector2i m_lastOffset = {};
		int32_t m_scrollAmountX = 64;
		int32_t m_scrollAmountY = 64;
		std::unordered_map<WIBase *, std::vector<CallbackHandle>> m_childCallbackHandles;
		void OnChildAdded(WIBase *child) override;
		void OnChildRemoved(WIBase *child) override;
		void UpdateFixedSizeStyles();
		void OnHScrollOffsetChanged(unsigned int offset);
		void OnVScrollOffsetChanged(unsigned int offset);
		void OnWrapperChildAdded(WIBase *child);
		void OnWrapperChildRemoved(WIBase *child);
		static void OnChildReleased(WIBase *child);
		static void OnChildSetSize(WIBase *child);
	  private:
		void ApplyScrollBarMode();
		void UpdateOverlayLayout(const Vector2i &size, bool needH, bool needV);
		void UpdateScrollBarReveal();
		bool IsCursorOverContainer();

		inline static ScrollBarMode s_defaultScrollBarMode = ScrollBarMode::Overlay;
		ScrollBarMode m_scrollBarMode = s_defaultScrollBarMode;
		bool m_autoHide = true;
		std::chrono::milliseconds m_autoHideDelay {900};
		std::chrono::steady_clock::time_point m_lastScrollActivity {};
		WIHandle m_hOuterFlexBox, m_hInnerFlexBox, m_hOverlay;
	};
	using namespace pragma::math::scoped_enum::bitwise;
};

export {
	REGISTER_ENUM_FLAGS(pragma::gui::types::WIScrollContainer::StateFlags)
}
