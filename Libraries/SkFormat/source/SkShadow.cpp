//=============================================================================
// SkShadow (CSS box-shadow)
//=============================================================================
#include "../include/SkShadow.hpp"

using namespace SkRoot;

namespace SkFormat {

	tShadowCss::tShadowCss() : tFormatShare(),
		m_OffsetX(),
		m_OffsetY(),
		m_Blur(),
		m_Spread(),
		m_Inset(false),
		m_Color() {}

	tShadowCss::tShadowCss(const tShadowCss& sShadow) : tFormatShare(sShadow),
		m_OffsetX(sShadow.m_OffsetX),
		m_OffsetY(sShadow.m_OffsetY),
		m_Blur(sShadow.m_Blur),
		m_Spread(sShadow.m_Spread),
		m_Inset(sShadow.m_Inset),
		m_Color(sShadow.m_Color) {}

	void tShadowCss::Clear() {
		tFormatShare::Clear();
		m_OffsetX = tUnitCss();
		m_OffsetY = tUnitCss();
		m_Blur = tUnitCss();
		m_Spread = tUnitCss();
		m_Inset = false;
		m_Color.NotUse(true);
	}

	tString tShadowCss::Key() {
		tStringStream wStream;
		wStream << "[" << m_OffsetX.Str();
		wStream << ":" << m_OffsetY.Str();
		wStream << ":" << m_Blur.Str();
		wStream << ":" << m_Spread.Str();
		wStream << ":" << (m_Inset ? "inset" : "");
		wStream << ":" << m_Color.Key();
		wStream << "]";
		return(wStream.str());
	}

	tString tShadowCss::Str() {
		if (Empty()) return("");
		tStringStream wStream;
		wStream << "box-shadow:";
		if (m_Inset) wStream << " inset";
		wStream << " " << (m_OffsetX.Empty() ? tString("0px") : m_OffsetX.Str());
		wStream << " " << (m_OffsetY.Empty() ? tString("0px") : m_OffsetY.Str());
		if (!m_Blur.Empty() || !m_Spread.Empty()) {
			wStream << " " << (m_Blur.Empty() ? tString("0px") : m_Blur.Str());
		}
		if (!m_Spread.Empty()) {
			wStream << " " << m_Spread.Str();
		}
		if (!m_Color.NotUse()) {
			wStream << " " << m_Color.StrKey();
		}
		return(wStream.str());
	}

	void tShadowCss::ApplyUnits(tVectorUnitCss* sVector) {
		if (sVector == nullptr) return;
		if (sVector->size() >= 1) m_OffsetX = (*sVector)[0];
		if (sVector->size() >= 2) m_OffsetY = (*sVector)[1];
		if (sVector->size() >= 3) m_Blur = (*sVector)[2];
		if (sVector->size() >= 4) m_Spread = (*sVector)[3];
	}

	void tShadowCss::OffsetX(tUnitCss sOffset) { m_OffsetX = sOffset; }
	tUnitCss& tShadowCss::OffsetX() { return(m_OffsetX); }

	void tShadowCss::OffsetY(tUnitCss sOffset) { m_OffsetY = sOffset; }
	tUnitCss& tShadowCss::OffsetY() { return(m_OffsetY); }

	void tShadowCss::Blur(tUnitCss sBlur) { m_Blur = sBlur; }
	tUnitCss& tShadowCss::Blur() { return(m_Blur); }

	void tShadowCss::Spread(tUnitCss sSpread) { m_Spread = sSpread; }
	tUnitCss& tShadowCss::Spread() { return(m_Spread); }

	void tShadowCss::Inset(tBool sInset) { m_Inset = sInset; }
	tBool tShadowCss::Inset() { return(m_Inset); }

	void tShadowCss::Color(tColorCss sColor) { m_Color = sColor; }
	tColorCss& tShadowCss::Color() { return(m_Color); }

	void tShadowCss::Json(Writer<StringBuffer>* sWriter) {
		sWriter->StartObject();
		sWriter->Key("ox");
		m_OffsetX.Json(sWriter);
		sWriter->Key("oy");
		m_OffsetY.Json(sWriter);
		sWriter->Key("bl");
		m_Blur.Json(sWriter);
		sWriter->Key("sp");
		m_Spread.Json(sWriter);
		sWriter->Key("in");
		sWriter->Bool(m_Inset);
		sWriter->Key("col");
		m_Color.Json(sWriter);
		sWriter->EndObject();
	}

	void tShadowCss::Json(const rapidjson::Value& sValue) {
		if (sValue.HasMember("ox")) m_OffsetX.Json(sValue["ox"]);
		if (sValue.HasMember("oy")) m_OffsetY.Json(sValue["oy"]);
		if (sValue.HasMember("bl")) m_Blur.Json(sValue["bl"]);
		if (sValue.HasMember("sp")) m_Spread.Json(sValue["sp"]);
		if (sValue.HasMember("in")) m_Inset = sValue["in"].GetBool();
		if (sValue.HasMember("col")) m_Color.Json(sValue["col"]);
	}

	tBool tShadowCss::Empty() {
		return(m_OffsetX.Empty() &&
			m_OffsetY.Empty() &&
			m_Blur.Empty() &&
			m_Spread.Empty() &&
			(m_Inset == false) &&
			m_Color.NotUse());
	}

	tBool tShadowCss::operator == (tShadowCss& sShadow) {
		return((m_OffsetX == sShadow.m_OffsetX) &&
			(m_OffsetY == sShadow.m_OffsetY) &&
			(m_Blur == sShadow.m_Blur) &&
			(m_Spread == sShadow.m_Spread) &&
			(m_Inset == sShadow.m_Inset) &&
			(m_Color == sShadow.m_Color));
	}

} // end of namespace
