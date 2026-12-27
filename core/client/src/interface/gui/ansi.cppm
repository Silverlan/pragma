// SPDX-FileCopyrightText: (c) 2026 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

export module pragma.client:gui.ansi;

export import pragma.shared;

export namespace pragma::gui {
	class AnsiTextConverter {
	  public:
		void Convert(std::string_view text, const std::optional<Color> &baseColor, std::string &out);
		void EndBatch(std::string &out);
	  private:
		void ApplySgr(std::string_view params);
		void Emit(std::string_view text, const std::optional<Color> &baseColor, std::string &out);
		void SetStyle(std::string &out, const std::optional<Color> &fg, bool underline);
		void CloseTags(std::string &out);

		std::optional<Color> m_fg;
		int m_fgIndex = -1;
		bool m_bold = false;
		bool m_underline = false;
		std::string m_pendingEscape; // sequence split over multiple chunks
		std::optional<Color> m_openFg;
		bool m_openUnderline = false;
	};
};
