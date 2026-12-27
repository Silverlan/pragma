// SPDX-FileCopyrightText: (c) 2019 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

export module pragma.client:gui.console;

export import :gui.ansi;
export import :gui.command_line_entry;
export import :gui.frame;

export namespace pragma::gui::types {
	class DLLCLIENT WIConsole : public WIBase {
	  public:
		static WIConsole *Open();
		static void Close();
		static WIConsole *GetConsole();

		enum class Mode : uint8_t { Standard = 0, SimplifiedOverlay, ExternalWindow, ExternalOwnership };

		WIConsole() = default;
		void Initialize() override;
		void OnRemove() override;
		void Think(const std::shared_ptr<prosper::IPrimaryCommandBuffer> &drawCmd) override;
		void RequestFocus() override;
		void OnDescendantFocusGained(WIBase &el) override;
		void OnDescendantFocusKilled(WIBase &el) override;

		WICommandLineEntry *GetCommandLineEntryElement();
		WITextEntry *GetTextLogElement();

		void SetPollConsoleOutput(bool poll);
		bool IsPollingConsoleOutput() const;

		void SetExternallyOwned(bool externallyOwned);
		bool IsExternallyOwned() const;

		void SetFrame(WIFrame &frame);
		WIFrame *GetFrame();

		const string::Utf8String &GetText() const;
		void SetText(const std::string &text);
		// This will only add complete lines (lines which have
		// been ended with a new-line character). Anything
		// remaining will be returned.
		std::string_view AppendText(const std::string &text);
		void Clear();

		void SetMaxLogLineCount(uint32_t count);
		uint32_t GetMaxLogLineCount() const;
	  private:
		void InitializeSnapAreas();
		void UpdateConsoleMode();
		void SetSimpleConsoleMode(bool simple, bool force = false);
		WISnapArea *CreateSnapTarget(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t xt, uint32_t yt, uint32_t wt, uint32_t ht);
		uint32_t m_maxLogLineCount = 1'000u;
		// Console output which hasn't been finished with a new-line character yet
		std::string m_pendingConsoleOutput = {};
		WIHandle m_hFrame = {};
		WIHandle m_hLog = {};
		WIHandle m_hCommandEntry = {};
		WIHandle m_hTopSnapArea = {};
		CallbackHandle m_cbConsoleOutput = {};
		CallbackHandle m_cbMainMenuVisibility = {};
		CallbackHandle m_cbCommandEntryVisibility = {};
		Mode m_mode = Mode::Standard;
		AnsiTextConverter m_ansi;
		bool m_pollConsoleOutput = false;

		WIHandle m_hScrollContainer;
		bool m_logLayoutDirty = true;
		void ScheduleLogLayout() { m_logLayoutDirty = true; }
		void UpdateLogLayout();

		Vector2i m_menuConsolePos = {};
		Vector2i m_menuConsoleSize = {};
	};
}
