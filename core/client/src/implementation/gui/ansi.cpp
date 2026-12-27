// SPDX-FileCopyrightText: (c) 2026 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

module pragma.client;

import :gui.ansi;

namespace {
	// Escape sequence syntax (ECMA-48)
	constexpr char ESC = '\x1b';
	constexpr char BEL = '\a';
	constexpr char CSI_INTRODUCER = '[';                // ESC [ : Control Sequence Introducer
	constexpr char OSC_INTRODUCER = ']';                // ESC ] : Operating System Command
	constexpr char ST_FINAL_BYTE = '\\';                // ESC \ : String Terminator
	constexpr char SGR_FINAL_BYTE = 'm';                // CSI ... m : Select Graphic Rendition
	constexpr unsigned char CSI_FINAL_BYTE_FIRST = '@'; // 0x40
	constexpr unsigned char CSI_FINAL_BYTE_LAST = '~';  // 0x7e
	constexpr size_t ESCAPE_PREFIX_LENGTH = 2;          // ESC + the byte following it
	constexpr size_t ST_LENGTH = 2;                     // ESC + ST_FINAL_BYTE

	// SGR parameters
	namespace sgr {
		constexpr int RESET = 0;
		constexpr int BOLD = 1;
		constexpr int UNDERLINE = 4;
		constexpr int NORMAL_INTENSITY = 22; // bold off
		constexpr int UNDERLINE_OFF = 24;
		constexpr int FG_FIRST = 30; // 30-37 are standard foreground colors
		constexpr int FG_LAST = 37;
		constexpr int FG_EXTENDED = 38;
		constexpr int FG_DEFAULT = 39;
		constexpr int BG_EXTENDED = 48;
		constexpr int FG_BRIGHT_FIRST = 90; // 90-97 are bright foreground colors
		constexpr int FG_BRIGHT_LAST = 97;

		// Color mode following FG_EXTENDED / BG_EXTENDED
		constexpr int MODE_RGB = 2; // 38;2;<r>;<g>;<b>
		constexpr int MODE_256 = 5; // 38;5;<index>
	}

	// 16 base colors (8 with bright variants)
	constexpr int BASE_COLOR_COUNT = 16;
	constexpr int BRIGHT_COLOR_OFFSET = BASE_COLOR_COUNT / 2;
	constexpr int NO_FG_INDEX = -1; // no base color
	constexpr int MAX_CHANNEL_VALUE = 255;
	constexpr uint8_t OPAQUE_ALPHA = MAX_CHANNEL_VALUE;

	// Layout of the 256-color palette: base colors (0-15), color cube (16-231), grayscale ramp (232-255)
	constexpr int CUBE_LEVELS = 6; // steps per channel
	constexpr int CUBE_FIRST_INDEX = BASE_COLOR_COUNT;
	constexpr int GRAYSCALE_FIRST_INDEX = CUBE_FIRST_INDEX + CUBE_LEVELS * CUBE_LEVELS * CUBE_LEVELS;
	constexpr int LAST_COLOR_INDEX = 255;
	// xterm channel intensities: 0 for level 0, otherwise BASE + level * STEP (95, 135, ..., 255)
	constexpr int CUBE_INTENSITY_BASE = 55;
	constexpr int CUBE_INTENSITY_STEP = 40;
	// xterm grayscale intensities: 8, 18, ..., 238
	constexpr int GRAY_INTENSITY_BASE = 8;
	constexpr int GRAY_INTENSITY_STEP = 10;

	// TODO Move these to theme constants
	const std::array<Color, BASE_COLOR_COUNT> PALETTE {// Standard: black, red, green, yellow, blue, magenta, cyan, white
	  Color {0, 0, 0, OPAQUE_ALPHA}, Color {205, 49, 49, OPAQUE_ALPHA}, Color {13, 188, 121, OPAQUE_ALPHA}, Color {229, 229, 16, OPAQUE_ALPHA}, Color {36, 114, 200, OPAQUE_ALPHA}, Color {188, 63, 188, OPAQUE_ALPHA}, Color {17, 168, 205, OPAQUE_ALPHA}, Color {229, 229, 229, OPAQUE_ALPHA},
	  // Bright
	  Color {102, 102, 102, OPAQUE_ALPHA}, Color {241, 76, 76, OPAQUE_ALPHA}, Color {35, 209, 139, OPAQUE_ALPHA}, Color {245, 245, 67, OPAQUE_ALPHA}, Color {59, 142, 234, OPAQUE_ALPHA}, Color {214, 112, 214, OPAQUE_ALPHA}, Color {41, 184, 219, OPAQUE_ALPHA},
	  Color {229, 229, 229, OPAQUE_ALPHA}};

	Color ansi256(int n)
	{
		n = std::clamp(n, 0, LAST_COLOR_INDEX);
		if(n < CUBE_FIRST_INDEX)
			return PALETTE[n];
		if(n < GRAYSCALE_FIRST_INDEX) {
			// Cube index = red * CUBE_LEVELS^2 + green * CUBE_LEVELS + blue
			n -= CUBE_FIRST_INDEX;
			auto intensity = [](int level) -> uint8_t { return level == 0 ? 0 : CUBE_INTENSITY_BASE + level * CUBE_INTENSITY_STEP; };
			return Color {intensity(n / (CUBE_LEVELS * CUBE_LEVELS)), intensity((n / CUBE_LEVELS) % CUBE_LEVELS), intensity(n % CUBE_LEVELS), OPAQUE_ALPHA};
		}
		uint8_t gray = GRAY_INTENSITY_BASE + (n - GRAYSCALE_FIRST_INDEX) * GRAY_INTENSITY_STEP;
		return Color {gray, gray, gray, OPAQUE_ALPHA};
	}
	// '{' becomes '\{'
	void append_escaped(std::string &out, std::string_view text)
	{
		for(auto c : text) {
			if(c == '{')
				out += '\\';
			out += c;
		}
	}
}

void pragma::gui::AnsiTextConverter::Convert(std::string_view in, const std::optional<Color> &baseColor, std::string &out)
{
	std::string joined;
	if(!m_pendingEscape.empty()) {
		joined = std::move(m_pendingEscape);
		m_pendingEscape.clear();
		joined.append(in);
		in = joined;
	}
	size_t i = 0, textStart = 0;
	auto flush = [&](size_t end) {
		if(end > textStart)
			Emit(in.substr(textStart, end - textStart), baseColor, out);
	};
	auto isFinalByte = [](char c) {
		auto u = static_cast<unsigned char>(c);
		return u >= CSI_FINAL_BYTE_FIRST && u <= CSI_FINAL_BYTE_LAST;
	};
	while(i < in.size()) {
		if(in[i] == ESC) {
			flush(i);
			if(i + 1 >= in.size()) {
				m_pendingEscape = std::string {in.substr(i)};
				return;
			}
			if(in[i + 1] == CSI_INTRODUCER) {
				auto paramStart = i + ESCAPE_PREFIX_LENGTH;
				auto j = paramStart;
				while(j < in.size() && !isFinalByte(in[j]))
					++j;
				if(j >= in.size()) {
					m_pendingEscape = std::string {in.substr(i)};
					return;
				}
				if(in[j] == SGR_FINAL_BYTE)
					ApplySgr(in.substr(paramStart, j - paramStart));
				i = j + 1; // all other CSI commands are dropped
			}
			else if(in[i + 1] == OSC_INTRODUCER) { // window title, hyperlinks: skip up to BEL or ST
				auto j = i + ESCAPE_PREFIX_LENGTH;
				while(j < in.size() && in[j] != BEL && !(in[j] == ESC && j + 1 < in.size() && in[j + 1] == ST_FINAL_BYTE))
					++j;
				if(j >= in.size()) {
					m_pendingEscape = std::string {in.substr(i)};
					return;
				}
				i = (in[j] == BEL) ? j + 1 : j + ST_LENGTH;
			}
			else
				i += ESCAPE_PREFIX_LENGTH;
			textStart = i;
			continue;
		}
		if(in[i] == '\r') {
			flush(i);
			if(!(i + 1 < in.size() && in[i + 1] == '\n')) { // "\r\n" is a plain newline ('\r' rewrites the line)
				CloseTags(out);
				out += '\r';
			}
			++i;
			textStart = i;
			continue;
		}
		++i;
	}
	flush(in.size());
}

void pragma::gui::AnsiTextConverter::Emit(std::string_view text, const std::optional<Color> &baseColor, std::string &out)
{
	auto fg = m_fg;
	if(!fg && m_fgIndex != NO_FG_INDEX) {
		// Bold turns a standard color into its bright variant
		auto useBright = m_bold && m_fgIndex < BRIGHT_COLOR_OFFSET;
		fg = PALETTE[m_fgIndex + (useBright ? BRIGHT_COLOR_OFFSET : 0)];
	}
	if(!fg)
		fg = baseColor;
	size_t start = 0;
	while(start < text.size()) {
		auto nl = text.find('\n', start);
		auto end = (nl == std::string_view::npos) ? text.size() : nl;
		if(end > start) {
			SetStyle(out, fg, m_underline);
			append_escaped(out, text.substr(start, end - start));
		}
		if(nl == std::string_view::npos)
			break;
		CloseTags(out);
		out += '\n';
		start = nl + 1;
	}
}

void pragma::gui::AnsiTextConverter::ApplySgr(std::string_view params)
{
	std::vector<int> v;
	size_t pos = 0;
	while(true) {
		auto end = params.find_first_of(";:", pos);
		auto token = params.substr(pos, end == std::string_view::npos ? std::string_view::npos : end - pos);
		v.push_back(token.empty() ? sgr::RESET : std::atoi(std::string {token}.c_str())); // "ESC[m" == reset
		if(end == std::string_view::npos)
			break;
		pos = end + 1;
	}
	auto clampByte = [](int x) { return static_cast<uint8_t>(std::clamp(x, 0, MAX_CHANNEL_VALUE)); };
	for(size_t i = 0; i < v.size(); ++i) {
		auto p = v[i];
		if(p == sgr::RESET) {
			m_fg.reset();
			m_fgIndex = NO_FG_INDEX;
			m_bold = m_underline = false;
		}
		else if(p == sgr::BOLD)
			m_bold = true;
		else if(p == sgr::NORMAL_INTENSITY)
			m_bold = false;
		else if(p == sgr::UNDERLINE)
			m_underline = true;
		else if(p == sgr::UNDERLINE_OFF)
			m_underline = false;
		else if(p == sgr::FG_DEFAULT) {
			m_fg.reset();
			m_fgIndex = NO_FG_INDEX;
		}
		else if(p >= sgr::FG_FIRST && p <= sgr::FG_LAST) {
			m_fg.reset();
			m_fgIndex = p - sgr::FG_FIRST;
		}
		else if(p >= sgr::FG_BRIGHT_FIRST && p <= sgr::FG_BRIGHT_LAST) {
			m_fg.reset();
			m_fgIndex = p - sgr::FG_BRIGHT_FIRST + BRIGHT_COLOR_OFFSET;
		}
		else if((p == sgr::FG_EXTENDED || p == sgr::BG_EXTENDED) && i + 1 < v.size()) {
			auto isFg = (p == sgr::FG_EXTENDED);
			auto mode = v[i + 1];
			auto argStart = i + 2; // first value after "38;<mode>" or "48;<mode>"
			if(mode == sgr::MODE_256 && argStart < v.size()) {
				if(isFg) {
					m_fg = ansi256(v[argStart]);
					m_fgIndex = NO_FG_INDEX;
				}
				i = argStart; // skip the consumed values
			}
			else if(mode == sgr::MODE_RGB) {
				auto r = argStart, g = argStart + 1, b = argStart + 2; // positions in v
				if(b < v.size()) {
					if(isFg) {
						m_fg = Color {clampByte(v[r]), clampByte(v[g]), clampByte(v[b]), OPAQUE_ALPHA};
						m_fgIndex = NO_FG_INDEX;
					}
					i = b; // skip the consumed values
				}
			}
		}
		// background colors (40-49, 100-107), italic, reverse, blink, etc. are ignored for now
	}
}

void pragma::gui::AnsiTextConverter::CloseTags(std::string &out)
{
	if(m_openFg) {
		out += "{[/c]}";
		m_openFg.reset();
	}
	if(m_openUnderline) {
		out += "{[/u]}";
		m_openUnderline = false;
	}
}
void pragma::gui::AnsiTextConverter::SetStyle(std::string &out, const std::optional<Color> &fg, bool underline)
{
	if(m_openFg.has_value() == fg.has_value() && (!fg || *m_openFg == *fg) && m_openUnderline == underline)
		return;
	CloseTags(out);
	if(underline) {
		out += "{[u]}";
		m_openUnderline = true;
	}
	if(fg) {
		out += "{[c:" + fg->ToHexColor() + "]}";
		m_openFg = fg;
	}
}
void pragma::gui::AnsiTextConverter::EndBatch(std::string &out) { CloseTags(out); }
