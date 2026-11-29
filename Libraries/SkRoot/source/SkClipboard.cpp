//=============================================================================
// SkClipboard  tClipboard
//==============================================================================
#include "../include/SkClipboard.hpp"

namespace SkRoot {

	namespace {
		// Windows turns "\n" into "\r\n" in the system clipboard. Compare without it.
		tString NormalizeNewLine(const tString& sText) {
			tString wResult;
			wResult.reserve(sText.size());
			for (tSize wIndex = 0; wIndex < sText.size(); wIndex++) {
				if (sText[wIndex] == '\r') {
					if ((wIndex + 1 < sText.size()) && (sText[wIndex + 1] == '\n')) {
						continue;
					}
					wResult.push_back('\n');
					continue;
				}
				wResult.push_back(sText[wIndex]);
			}
			return(wResult);
		}
	}

	tClipboard::tReadSystem tClipboard::s_ReadSystem = nullptr;
	tClipboard::tWriteSystem tClipboard::s_WriteSystem = nullptr;

	tClipboard::tClipboard() : tClass(),m_Text(),m_Plain(),m_HasPlain(false) {}

	void tClipboard::System(tReadSystem sRead, tWriteSystem sWrite) {
		s_ReadSystem = sRead;
		s_WriteSystem = sWrite;
	}

	tBool tClipboard::HasSystem() {
		return((s_ReadSystem != nullptr) && (s_WriteSystem != nullptr));
	}

	void tClipboard::Text(tString sText) {
		m_Text = sText;
		m_Plain.clear();
		m_HasPlain = false;
	}

	tString tClipboard::Text() { return(m_Text); }

	void tClipboard::Set(tString sPayload, tString sPlain) {
		m_Text = sPayload;
		m_Plain = sPlain;
		m_HasPlain = true;
		if (s_WriteSystem != nullptr) {
			s_WriteSystem(m_Plain);
		}
	}

	tString tClipboard::PlainText() {
		return(m_HasPlain ? m_Plain : m_Text);
	}

	void tClipboard::Refresh() {
		if (!HasSystem()) {
			return;
		}
		// A payload set without plain text (Text) belongs to this process only.
		if (!m_HasPlain && !m_Text.empty()) {
			return;
		}
		tString wSystem;
		if (!s_ReadSystem(wSystem) || wSystem.empty()) {
			return;
		}
		if (m_HasPlain && (NormalizeNewLine(wSystem) == NormalizeNewLine(m_Plain))) {
			return;
		}
		// Another application copied something: its text is the content now.
		m_Text = wSystem;
		m_Plain = wSystem;
		m_HasPlain = true;
	}
}
