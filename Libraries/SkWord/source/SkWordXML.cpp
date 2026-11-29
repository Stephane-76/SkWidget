//=============================================================================
// SkWordXML.cpp
// <word><p align="left"><r font="Arial" size="14pt" color="#000000"
// weight="400" style="normal" underline="false" strike="false">Hello</r></p></word>
// Space and tab runs use type="space" and type="tab". A return is a new <p>.
//=============================================================================
#include "../include/SkWordXML.hpp"
#include "SkXmlNode.hpp"

#include "rapidxml.hpp"

#include <cstdlib>
#include <iostream>
#include <utility>
#include <vector>

namespace SkWord {

	namespace {

		struct tSlice {
			tTypeRun m_Type;
			t16String m_Text;
			tWordFormat* m_Format;
		};

		struct tBlock {
			tTextAlign m_Align;
			tUnitCss m_LineHeight;
			std::vector<tSlice> m_Slices;

			tBlock() : m_Align(tTextAlign::left), m_LineHeight(), m_Slices() {}
		};

		const tChar* AlignName(tTextAlign sAlign) {
			switch (sAlign) {
			case tTextAlign::right: return "right";
			case tTextAlign::center: return "center";
			case tTextAlign::justify: return "justify";
			default: return "left";
			}
		}

		tTextAlign ParseAlign(const tChar* sText) {
			if (sText == nullptr) return tTextAlign::left;
			tString wText(sText);
			if (wText == "right") return tTextAlign::right;
			if (wText == "center") return tTextAlign::center;
			if (wText == "justify") return tTextAlign::justify;
			return tTextAlign::left;
		}

		const tChar* StyleName(tFontStyle sStyle) {
			switch (sStyle) {
			case tFontStyle::italic: return "italic";
			case tFontStyle::oblique: return "oblique";
			default: return "normal";
			}
		}

		tBool ParseStyle(const tChar* sText, tFontStyle& sStyle) {
			if (sText == nullptr || sText[0] == 0) return false;
			tString wText(sText);
			if (wText == "italic") sStyle = tFontStyle::italic;
			else if (wText == "oblique") sStyle = tFontStyle::oblique;
			else sStyle = tFontStyle::normal;
			return true;
		}

		tUnitCss ParseUnit(const tChar* sText) {
			if (sText == nullptr || sText[0] == 0) {
				return tUnitCss();
			}
			tChar* wEnd = nullptr;
			tFloat wValue = std::strtof(sText, &wEnd);
			tString wUnit = (wEnd != nullptr) ? tString(wEnd) : tString();
			tUnitMetrics wMetrics = tUnitMetrics::pixels;
			if (wUnit == "cm") wMetrics = tUnitMetrics::centimeters;
			else if (wUnit == "mm") wMetrics = tUnitMetrics::millimeters;
			else if (wUnit == "pt") wMetrics = tUnitMetrics::points;
			else if (wUnit == "in") wMetrics = tUnitMetrics::inches;
			else if (wUnit == "pc") wMetrics = tUnitMetrics::picas;
			else if (wUnit == "%") wMetrics = tUnitMetrics::percent;
			else if (wUnit == "em") wMetrics = tUnitMetrics::em;
			return tUnitCss(wValue, wMetrics);
		}

		tString ColorText(SkColor sColor) {
			tColorCss wColor;
			wColor.Color(sColor);
			return wColor.ColorHex();
		}

		tBool ParseColor(const tChar* sText, SkColor& sColor) {
			if (sText == nullptr || sText[0] == 0) return false;
			tString wText(sText);
			if (!wText.empty() && wText[0] == '#') {
				wText.erase(0, 1);
			}
			if (wText.size() != 6 && wText.size() != 8) return false;
			try {
				tColorCss wColor;
				wColor.ColorHex(wText);
				sColor = wColor.Color();
				return true;
			} catch (...) {
				return false;
			}
		}

		tBool ParseInt(const tChar* sText, tInt& sValue) {
			if (sText == nullptr || sText[0] == 0) return false;
			tChar* wEnd = nullptr;
			long wValue = std::strtol(sText, &wEnd, 10);
			if (wEnd == sText) return false;
			sValue = tInt(wValue);
			return true;
		}

		tBool ParseBool(const tChar* sText, tBool& sValue) {
			if (sText == nullptr || sText[0] == 0) return false;
			tString wText(sText);
			if (wText == "true" || wText == "1") {
				sValue = true;
				return true;
			}
			if (wText == "false" || wText == "0") {
				sValue = false;
				return true;
			}
			return false;
		}

		void AppendEscaped(tString& sOut, const tString& sText) {
			for (tChar wChar : sText) {
				switch (wChar) {
				case '&': sOut += "&amp;"; break;
				case '<': sOut += "&lt;"; break;
				case '>': sOut += "&gt;"; break;
				case '"': sOut += "&quot;"; break;
				default: sOut.push_back(wChar); break;
				}
			}
		}

		void AppendFormat(tString& sOut, tWordFormat* sFormat) {
			if (sFormat == nullptr) return;
			sOut += " font=\"";
			AppendEscaped(sOut, sFormat->FontName());
			sOut += "\" size=\"";
			AppendEscaped(sOut, sFormat->FontSize().Str());
			sOut += "\" color=\"";
			AppendEscaped(sOut, ColorText(sFormat->FontColor()));
			sOut += "\" weight=\"";
			sOut += std::to_string(sFormat->Weight());
			sOut += "\" style=\"";
			sOut += StyleName(sFormat->FontStyle());
			sOut += "\" underline=\"";
			sOut += sFormat->Underline() ? "true" : "false";
			sOut += "\" strike=\"";
			sOut += sFormat->Strike() ? "true" : "false";
			sOut += "\"";
		}

		// rapidxml::print fails two-phase lookup on this Clang, so the writer
		// emits the same tags the reader parses with RapidXML.
		tString PrintBlocks(const std::vector<tBlock>& sBlocks, tBool sEmptyAsWord) {
			if (sBlocks.empty()) {
				return sEmptyAsWord ? tString("<word/>") : tString();
			}
			tString wXml = "<word>";
			for (const tBlock& wBlock : sBlocks) {
				wXml += "<p align=\"";
				wXml += AlignName(wBlock.m_Align);
				wXml += "\"";
				tUnitCss wLine = wBlock.m_LineHeight;
				if (!wLine.Empty() && wLine.Str() != "0px") {
					wXml += " line-height=\"";
					AppendEscaped(wXml, wLine.Str());
					wXml += "\"";
				}
				wXml += ">";
				for (const tSlice& wSlice : wBlock.m_Slices) {
					wXml += "<r";
					AppendFormat(wXml, wSlice.m_Format);
					if (wSlice.m_Type == tTypeRun::Space) {
						wXml += " type=\"space\"/>";
					} else if (wSlice.m_Type == tTypeRun::Tab) {
						wXml += " type=\"tab\"/>";
					} else {
						wXml += ">";
						AppendEscaped(wXml, Utf16ToUtf8(wSlice.m_Text));
						wXml += "</r>";
					}
				}
				wXml += "</p>";
			}
			wXml += "</word>";
			return wXml;
		}

		void CollectParagraph(tParagraph* sParagraph, std::vector<tBlock>& sBlocks) {
			if (sParagraph == nullptr) return;
			tBlock wBlock;
			wBlock.m_Align = sParagraph->TextAlign();
			wBlock.m_LineHeight = sParagraph->LineHeight();
			for (tSize wIndex = 0; wIndex < sParagraph->Size(); wIndex++) {
				tRun* wRun = sParagraph->Run(wIndex);
				if (wRun == nullptr) continue;
				tTypeRun wType = wRun->TypeRun();
				if (wType != tTypeRun::Word && wType != tTypeRun::Space && wType != tTypeRun::Tab) continue;
				tSlice wSlice;
				wSlice.m_Type = wType;
				wSlice.m_Text = (wType == tTypeRun::Word) ? wRun->String() : t16String();
				wSlice.m_Format = wRun->WordFormat();
				wBlock.m_Slices.push_back(wSlice);
			}
			sBlocks.push_back(wBlock);
		}

		std::vector<tBlock> CollectDocument(tWordProcess* sWord) {
			std::vector<tBlock> wBlocks;
			if (sWord == nullptr) return wBlocks;
			tBool wAfterReturn = false;
			for (tCursorIndex wIndex = 0; wIndex < sWord->ParagraphCount(); wIndex++) {
				tParagraph* wParagraph = sWord->Paragraph(wIndex);
				if (wParagraph == nullptr) continue;
				tBool wReturn = false;
				tBool wContent = false;
				for (tSize wRunIndex = 0; wRunIndex < wParagraph->Size(); wRunIndex++) {
					tRun* wRun = wParagraph->Run(wRunIndex);
					if (wRun == nullptr) continue;
					tTypeRun wType = wRun->TypeRun();
					if (wType == tTypeRun::Return) wReturn = true;
					if (wType == tTypeRun::Word || wType == tTypeRun::Space || wType == tTypeRun::Tab || wType == tTypeRun::Return) {
						wContent = true;
					}
				}
				// The paragraph after a return is a real line, even when it only
				// holds the end-of-text marker.
				if (!wContent && !wAfterReturn) continue;
				CollectParagraph(wParagraph, wBlocks);
				wAfterReturn = wReturn;
			}
			return wBlocks;
		}

		std::vector<tBlock> CollectSelection(tWordProcess* sWord, tCursorWord sBegin, tCursorWord sEnd) {
			std::vector<tBlock> wBlocks;
			if (sWord == nullptr || !sBegin.Active() || !sEnd.Active()) return wBlocks;
			if (sEnd < sBegin) std::swap(sBegin, sEnd);
			tCursorWord wCursor(sBegin);
			tBlock wBlock;
			tBool wHasBlock = false;
			tBool wAfterReturn = false;
			tRun* wOpen = nullptr;
			t16String wAcc;

			auto wClose = [&]() {
				if (wOpen == nullptr || wAcc.empty()) {
					wOpen = nullptr;
					wAcc.clear();
					return;
				}
				tSlice wSlice;
				wSlice.m_Type = tTypeRun::Word;
				wSlice.m_Text = wAcc;
				wSlice.m_Format = wOpen->WordFormat();
				wBlock.m_Slices.push_back(wSlice);
				wOpen = nullptr;
				wAcc.clear();
			};
			auto wOpenBlock = [&](tParagraph* sParagraph) {
				if (wHasBlock || sParagraph == nullptr) return;
				wBlock.m_Align = sParagraph->TextAlign();
				wBlock.m_LineHeight = sParagraph->LineHeight();
				wHasBlock = true;
				wAfterReturn = false;
			};

			while (wCursor < sEnd) {
				tRun* wRun = wCursor.Run();
				if (wRun == nullptr) break;
				tParagraph* wParagraph = wCursor.Paragraph();
				switch (wRun->TypeRun()) {
				case tTypeRun::Word:
					wOpenBlock(wParagraph);
					if (wOpen != wRun) {
						wClose();
						wOpen = wRun;
					}
					if (wCursor.m_Char >= 0 && wCursor.m_Char < tCursorIndex(wRun->String().length())) {
						wAcc += wRun->String()[wCursor.m_Char];
					}
					break;
				case tTypeRun::Space:
				case tTypeRun::Tab:
					wOpenBlock(wParagraph);
					wClose();
					{
						tSlice wSlice;
						wSlice.m_Type = wRun->TypeRun();
						wSlice.m_Format = wRun->WordFormat();
						wBlock.m_Slices.push_back(wSlice);
					}
					break;
				case tTypeRun::Return:
					wOpenBlock(wParagraph);
					wClose();
					wBlocks.push_back(wBlock);
					wBlock = tBlock();
					wHasBlock = false;
					wAfterReturn = true;
					break;
				default:
					break;
				}
				if (!wCursor.Right()) break;
			}
			wClose();
			if (wHasBlock) {
				wBlocks.push_back(wBlock);
			} else if (wAfterReturn) {
				tParagraph* wParagraph = wCursor.Paragraph();
				if (wParagraph != nullptr) {
					wBlock.m_Align = wParagraph->TextAlign();
					wBlock.m_LineHeight = wParagraph->LineHeight();
				}
				wBlocks.push_back(wBlock);
			}
			return wBlocks;
		}

		tWordFormat* ResolveFormat(tWordFormat* sDefault, const tChar* sFont, const tChar* sSize, const tChar* sColor, const tChar* sWeight, const tChar* sStyle, const tChar* sUnderline, const tChar* sStrike) {
			tString wFont = "Arial";
			tUnitCss wSize(14, tUnitMetrics::points);
			SkColor wColor = t_Color::Black;
			tFontStyle wStyle = tFontStyle::normal;
			tInt wWeight = 400;
			tBool wUnderline = false;
			tBool wStrike = false;
			if (sDefault != nullptr) {
				wFont = sDefault->FontName();
				wSize = sDefault->FontSize();
				wColor = sDefault->FontColor();
				wStyle = sDefault->FontStyle();
				wWeight = sDefault->Weight();
				wUnderline = sDefault->Underline();
				wStrike = sDefault->Strike();
			}
			if (sFont != nullptr && sFont[0] != 0) wFont = sFont;
			if (sSize != nullptr && sSize[0] != 0) wSize = ParseUnit(sSize);
			ParseColor(sColor, wColor);
			ParseStyle(sStyle, wStyle);
			ParseInt(sWeight, wWeight);
			ParseBool(sUnderline, wUnderline);
			ParseBool(sStrike, wStrike);
			return tWordFormats::Instance()->Get(wFont, wSize, wColor, wStyle, wWeight, wUnderline, wStrike);
		}

		// One reference from Get, plus one per run. Delete the Get reference
		// so the runs are the owners.
		void PushText(tParagraph*& sParagraph, tParagraphVector& sOut, tWordFormat* sFormat, const t16String& sText) {
			t16String wWord;
			auto wFlush = [&]() {
				if (wWord.empty()) return;
				sParagraph->PushRun(new tRun(sFormat, wWord));
				wWord.clear();
			};
			for (t16Char wChar : sText) {
				if (wChar != kReturn && wChar != kTab && wChar != kSpace && wChar != kEnd) {
					wWord += wChar;
					continue;
				}
				wFlush();
				if (wChar == kEnd) continue;
				sParagraph->PushRun(new tRun(sFormat, t16String(1, wChar)));
				if (wChar == kReturn) {
					sOut.push_back(sParagraph);
					tParagraph* wNext = new tParagraph();
					wNext->TextAlign(sParagraph->TextAlign());
					wNext->LineHeight(sParagraph->LineHeight());
					sParagraph = wNext;
				}
			}
			wFlush();
		}

		void AppendRun(tParagraph*& sParagraph, tParagraphVector& sOut, tWordFormat* sDefault, const tChar* sType, const tChar* sText, const tChar* sFont, const tChar* sSize, const tChar* sColor, const tChar* sWeight, const tChar* sStyle, const tChar* sUnderline, const tChar* sStrike) {
			tWordFormat* wFormat = ResolveFormat(sDefault, sFont, sSize, sColor, sWeight, sStyle, sUnderline, sStrike);
			tString wType = (sType != nullptr) ? sType : "";
			if (wType == "space") {
				sParagraph->PushRun(new tRun(wFormat, t16String(1, kSpace)));
			} else if (wType == "tab") {
				sParagraph->PushRun(new tRun(wFormat, t16String(1, kTab)));
			} else if (sText != nullptr && sText[0] != 0) {
				PushText(sParagraph, sOut, wFormat, Utf8ToUtf16(sText));
			}
			tWordFormats::Instance()->Delete(wFormat);
		}

		tString ElementText(rapidxml::xml_node<tChar>* sNode) {
			tString wText;
			if (sNode == nullptr) return wText;
			for (rapidxml::xml_node<tChar>* wChild = sNode->first_node(); wChild != nullptr; wChild = wChild->next_sibling()) {
				if (wChild->type() != rapidxml::node_data && wChild->type() != rapidxml::node_cdata) continue;
				if (wChild->value() != nullptr) wText += wChild->value();
			}
			return wText;
		}

		const tChar* Attr(rapidxml::xml_node<tChar>* sNode, const tChar* sName) {
			if (sNode == nullptr) return nullptr;
			rapidxml::xml_attribute<tChar>* wAttribute = sNode->first_attribute(sName);
			if (wAttribute == nullptr) return nullptr;
			return wAttribute->value();
		}

		void ReadParagraphNode(rapidxml::xml_node<tChar>* sNode, tParagraphVector& sOut, tWordFormat* sDefault) {
			if (sNode == nullptr) return;
			tParagraph* wParagraph = new tParagraph();
			wParagraph->TextAlign(ParseAlign(Attr(sNode, "align")));
			const tChar* wLine = Attr(sNode, "line-height");
			if (wLine != nullptr && wLine[0] != 0) {
				wParagraph->LineHeight(ParseUnit(wLine));
			}
			for (rapidxml::xml_node<tChar>* wChild = sNode->first_node("r"); wChild != nullptr; wChild = wChild->next_sibling("r")) {
				const tChar* wText = Attr(wChild, "text");
				tString wBody;
				if (wText == nullptr) {
					wBody = ElementText(wChild);
					wText = wBody.c_str();
				}
				AppendRun(wParagraph, sOut, sDefault, Attr(wChild, "type"), wText, Attr(wChild, "font"), Attr(wChild, "size"), Attr(wChild, "color"), Attr(wChild, "weight"), Attr(wChild, "style"), Attr(wChild, "underline"), Attr(wChild, "strike"));
			}
			sOut.push_back(wParagraph);
		}

		void ReadXmlNode(SkUI::tXmlNode* sNode, tParagraphVector& sOut, tWordFormat* sDefault) {
			if (sNode == nullptr || sNode->Name() != "p") return;
			tParagraph* wParagraph = new tParagraph();
			wParagraph->TextAlign(ParseAlign(sNode->Attribute("align")));
			const tChar* wLine = sNode->Attribute("line-height");
			if (wLine != nullptr && wLine[0] != 0) {
				wParagraph->LineHeight(ParseUnit(wLine));
			}
			for (SkUI::tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
				if (wChild->Name() != "r") continue;
				const tChar* wText = wChild->Attribute("text");
				tString wBody;
				if (wText == nullptr) {
					wBody = wChild->Text();
					wText = wBody.c_str();
				}
				AppendRun(wParagraph, sOut, sDefault, wChild->Attribute("type"), wText, wChild->Attribute("font"), wChild->Attribute("size"), wChild->Attribute("color"), wChild->Attribute("weight"), wChild->Attribute("style"), wChild->Attribute("underline"), wChild->Attribute("strike"));
			}
			sOut.push_back(wParagraph);
		}

	}

	tString tWordXml::Write(tWordProcess* sWord) {
		return PrintBlocks(CollectDocument(sWord), true);
	}

	tString tWordXml::Write(tWordProcess* sWord, tCursorWord sBegin, tCursorWord sEnd) {
		return PrintBlocks(CollectSelection(sWord, sBegin, sEnd), false);
	}

	tString tWordXml::PlainText(tWordProcess* sWord, tCursorWord sBegin, tCursorWord sEnd) {
		tString wText;
		std::vector<tBlock> wBlocks = CollectSelection(sWord, sBegin, sEnd);
		for (tSize wBlockIndex = 0; wBlockIndex < wBlocks.size(); wBlockIndex++) {
			if (wBlockIndex > 0) wText.push_back('\n');
			for (const tSlice& wSlice : wBlocks[wBlockIndex].m_Slices) {
				if (wSlice.m_Type == tTypeRun::Space) wText.push_back(' ');
				else if (wSlice.m_Type == tTypeRun::Tab) wText.push_back('\t');
				else wText += Utf16ToUtf8(wSlice.m_Text);
			}
		}
		return wText;
	}

	tBool tWordXml::Read(const tString& sXml, tParagraphVector& sOut, tWordFormat* sDefault) {
		if (sXml.empty()) return false;
		std::vector<tChar> wBuffer(sXml.begin(), sXml.end());
		wBuffer.push_back('\0');
		rapidxml::xml_document<tChar> wDoc;
		try {
			wDoc.parse<0>(wBuffer.data());
		} catch (const rapidxml::parse_error& wError) {
			std::cerr << "SkWord: XML parse failed " << wError.what() << std::endl;
			return false;
		}
		tSize wBefore = sOut.size();
		rapidxml::xml_node<tChar>* wRoot = wDoc.first_node();
		if (wRoot == nullptr) return false;
		tString wName = (wRoot->name() != nullptr) ? wRoot->name() : "";
		if (wName == "p") {
			ReadParagraphNode(wRoot, sOut, sDefault);
		} else {
			for (rapidxml::xml_node<tChar>* wChild = wRoot->first_node("p"); wChild != nullptr; wChild = wChild->next_sibling("p")) {
				ReadParagraphNode(wChild, sOut, sDefault);
			}
		}
		return sOut.size() > wBefore;
	}

	tBool tWordXml::Read(SkUI::tXmlNode* sNode, tParagraphVector& sOut, tWordFormat* sDefault) {
		if (sNode == nullptr) return false;
		tSize wBefore = sOut.size();
		if (sNode->Name() == "p") {
			ReadXmlNode(sNode, sOut, sDefault);
		} else {
			for (SkUI::tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
				if (wChild->Name() == "p") {
					ReadXmlNode(wChild, sOut, sDefault);
				}
			}
		}
		return sOut.size() > wBefore;
	}

}
