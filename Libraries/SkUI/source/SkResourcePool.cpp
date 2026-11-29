//= ============================================================================
// SResource Pool
/**
 * @page SkResource
 * @par
 * @par Resource for managment of Svg, Png, Ico
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkResourcePool.hpp"
#include "../include/SkWindow.hpp"
namespace SkUI {

#define _DebugResource

	// Ressource SVG ==========================================================
	tResourceSvg::tResourceSvg(tString sKey) : tVirtualClass(), m_Key(sKey) {}
	tResourceSvg::~tResourceSvg() {};

	SkSize tResourceSvg::ContainerSize() {
		if (m_Dom != nullptr) {
			return(m_Dom->containerSize());
		}
	return(SkSize{ 0,0 });

	}

	tBool tResourceSvg::Load(tString sFileName) {
		sk_sp<SkData> wData = SkData::MakeFromFileName(sFileName.c_str());
        if (wData.get()==nullptr) {
			SkDebugf("Resource not found: \"%s\"\n", sFileName.c_str());
			return(false);
		}
        tBool wOk=LoadFromData(wData);
        if (!wOk) {
            SkDebugf("Invalid Resource svg : \"%s\"\n", sFileName.c_str());
        }
		return(wOk);
	};

    tBool tResourceSvg::LoadFromData(sk_sp<SkData> sData) {
        SkMemoryStream svgStream(sData);
        
        m_Dom = SkSVGDOM::MakeFromStream(svgStream);
        if (m_Dom) {
            return(true);
        }
        return(false);
    }

	void tResourceSvg::Paint(SkCanvas* sCanvas, SkRect sRect) {
		if ((m_Dom == nullptr) || sRect.isEmpty()) {
			return;
		}
		const SkSize wSize = m_Dom->containerSize();
		sCanvas->save();
		if ((wSize.fWidth > 0) && (wSize.fHeight > 0)) {
			// One scale keeps the viewBox ratio. A wide target must not stretch the glyph.
			SkScalar wScale = sRect.width() / wSize.fWidth;
			SkScalar wScaleY = sRect.height() / wSize.fHeight;
			if (wScaleY < wScale) {
				wScale = wScaleY;
			}
			SkScalar wDrawW = wSize.fWidth * wScale;
			SkScalar wDrawH = wSize.fHeight * wScale;
			sCanvas->translate(sRect.centerX() - wDrawW * 0.5f, sRect.centerY() - wDrawH * 0.5f);
			sCanvas->scale(wScale, wScale);
		} else {
			// No width or height on the file: map the viewBox onto the destination.
			sCanvas->translate(sRect.fLeft, sRect.fTop);
			m_Dom->setContainerSize(SkSize::Make(sRect.width(), sRect.height()));
		}
		m_Dom->render(sCanvas);
		if ((wSize.fWidth <= 0) || (wSize.fHeight <= 0)) {
			m_Dom->setContainerSize(wSize);
		}
		sCanvas->restore();
	}

    // Ressource SVG ==========================================================
    tResourceImage::tResourceImage(tString sKey) : tVirtualClass(), m_Key(sKey) {}
    tResourceImage::~tResourceImage() {};

    SkSize tResourceImage::ContainerSize() {
        if (m_Image != nullptr) {
            SkScalar wWidth=m_Image.get()->width();
            SkScalar wHeight=m_Image.get()->height();
            return(SkSize{wWidth,wHeight});
        }
        return(SkSize{ 0,0 });
    }

    tBool tResourceImage::Load(tString sFileName) {
        sk_sp<SkData> wData = SkData::MakeFromFileName(sFileName.c_str());
        if (wData.get()==nullptr) {
            SkDebugf("Resource not found: \"%s\"\n", sFileName.c_str());
            return(false);
        }
        tBool wOk=LoadFromData(wData);
        if (!wOk) {
            SkDebugf("Invalid Resource Image : \"%s\"\n", sFileName.c_str());
        }
        return(wOk);
    };

    tBool tResourceImage::LoadFromData(sk_sp<SkData> sData) {
        m_Image = SkImages::DeferredFromEncodedData(sData);
        return(m_Image!=nullptr);
    }

    void tResourceImage::Paint(SkCanvas* sCanvas, SkRect sRect) {
        if (m_Image == nullptr) {
            return;
        }
        //const SkSize wSize = m_Dom->containerSize();
        sCanvas->save();
        sCanvas->translate(sRect.fLeft, sRect.fTop);
        SkSize wSize=ContainerSize();
        sCanvas->scale(sRect.width() / wSize.width() , sRect.height()/ wSize.height());
        
        sCanvas->drawImage(m_Image,0, 0);
        
        //if (m_Dom) m_Dom->render(sCanvas);
        sCanvas->restore();
    }

    // SkFontTTF ==================================================================
    tResourceFont::tResourceFont() :  tClass() , m_Name() {}
    tResourceFont::~tResourceFont() {
    }

    tString tResourceFont::Name() { return(m_Name); }

    void tResourceFont::MakeResourceAsTypeface(const tChar* sResource,tSize sLength, tInt sTtcIndex) {
        sk_sp<SkData> wData=SkData::MakeWithCopy(sResource,sLength);
        m_Typeface= tWindow::Instance()->FontMgr().get()->makeFromData(wData,0);
        m_Name="";
        if (m_Typeface.get()!=nullptr) {
            SkString wFamilyName;
            m_Typeface.get()->getFamilyName(&wFamilyName);
            m_Name=tString(wFamilyName.c_str());
        }
    
    }
    SkTypeface* tResourceFont::Typeface() { return(m_Typeface.get()); };

	// Resource Manager =======================================================
	tResourceRoot::tResourceRoot() : tVirtualClass(), m_Directory("") {}
	tResourceRoot::~tResourceRoot() {
		for (auto wResource : m_ResourceSvgMap) {
			delete(wResource.second);
		}
        for (auto wResource : m_ResourceFontMap) {
            delete(wResource.second);
        }
        for (auto wResource : m_ResourceImageMap) {
            delete(wResource.second);
        }
	};

	void tResourceRoot::Directory(tString sDirectory) {
        m_Directory = sDirectory;
    }

	tString tResourceRoot::Directory() { return(m_Directory); }

	tResourceSvg* tResourceRoot::EnsureSvg(tString sKey) {
		tResourceSvgMap::iterator wIterator = m_ResourceSvgMap.find(sKey);
		if (wIterator != m_ResourceSvgMap.end()) {
			return (*wIterator).second;
		}
		// LoadSvg stores the key without the extension (FileNameWE).
		tString wFileName = sKey;
		if ((wFileName.size() < 4) || (wFileName.compare(wFileName.size() - 4, 4, ".svg") != 0)) {
			wFileName += ".svg";
		}
		tString wPath = m_Directory + "/svg/" + wFileName;
		tResourceSvg* wResourceSvg = new tResourceSvg(sKey);
		if (!wResourceSvg->Load(wPath)) {
			delete wResourceSvg;
			SkDebugf("Unknow Resource svg : \"%s\"\n", sKey.c_str());
			return nullptr;
		}
		m_ResourceSvgMap[sKey] = wResourceSvg;
		return wResourceSvg;
	}

	SkSize tResourceRoot::ContainerSvgSize(tString sKey) {
		tResourceSvg* wResourceSvg = EnsureSvg(sKey);
		if (wResourceSvg == nullptr) {
			return(SkSize{ 0,0 });
		}
		return(wResourceSvg->ContainerSize());
	}

	tBool tResourceRoot::RasterSvg(tString sKey, tInt sSide, void* sPixels, tInt sRowBytes) {
		if ((sPixels == nullptr) || (sSide < 1) || (sRowBytes < sSide * 4)) {
			return false;
		}
		tResourceSvg* wResourceSvg = EnsureSvg(sKey);
		if (wResourceSvg == nullptr) {
			return false;
		}
		// BGRA matches a Windows DIB and a little-endian CGImage.
		SkImageInfo wInfo = SkImageInfo::Make(sSide, sSide, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
		sk_sp<SkSurface> wSurface = SkSurfaces::Raster(wInfo);
		if (wSurface == nullptr) {
			return false;
		}
		wSurface->getCanvas()->clear(SK_ColorTRANSPARENT);
		wResourceSvg->Paint(wSurface->getCanvas(), SkRect::MakeWH(SkScalar(sSide), SkScalar(sSide)));
		return wSurface->readPixels(wInfo, sPixels, static_cast<size_t>(sRowBytes), 0, 0);
	}

	void tResourceRoot::PaintSvg(tString sKey, SkCanvas* sCanvas, SkRect sRect) {
		tResourceSvg* wResourceSvg = EnsureSvg(sKey);
		if (wResourceSvg == nullptr) {
			return;
		}
		wResourceSvg->Paint(sCanvas, sRect);
	}

	void tResourceRoot::LoadSvgFrom(tString sDirectory) {
        if (!std::filesystem::exists(sDirectory)) return;
		for (const auto& entry : std::filesystem::directory_iterator(sDirectory.c_str())) {
			tFile wFile(Utf16ToUtf8(entry.path().u16string()));
			if (wFile.Extension() != "svg") {
				continue;
			}
			tString wKey = wFile.FileNameWE();
			tResourceSvgMap::iterator wIterator = m_ResourceSvgMap.find(wKey);
			if (wIterator != m_ResourceSvgMap.end()) {
				delete wIterator->second;
			}
			tResourceSvg* wResourceSvg = new tResourceSvg(wKey);
			m_ResourceSvgMap[wKey] = wResourceSvg;
			wResourceSvg->Load(Utf16ToUtf8(entry.path().u16string()));
#ifdef DebugResource
			std::cout << entry.path() << std::endl;
#endif // DebugResource
		}
	}

	void tResourceRoot::LoadSvg() {
		LoadSvgFrom(m_Directory + "/svg");
	}

    void tResourceRoot::LoadSvgFromData(tString sKey,sk_sp<SkData> sData){
        tResourceSvgMap::iterator wIterator;
        wIterator = m_ResourceSvgMap.find(sKey);
        if (wIterator == m_ResourceSvgMap.end()) {
            tResourceSvg* wResourceSvg = new tResourceSvg(sKey);
            m_ResourceSvgMap[sKey] = wResourceSvg;
            wResourceSvg->LoadFromData(sData);
        }
    }


	void tResourceRoot::GetListOfSvg(tVectorString& sVectorOfSvg) {
		for (auto wResource : m_ResourceSvgMap) {
			sVectorOfSvg.push_back(wResource.first);
		}

	}

    tBool tResourceRoot::LoadFont(tString sFileName) {
#ifdef DebugResource
        std::cout << "LoadFile font " << sFileName << std::endl;
#endif //DebugResource
        tFile wFile(sFileName);
        if (wFile.Exist()) {
            tChar* wBuffer=wFile.LoadAndAllocBuffer();
            tResourceFont* wFontTTF=new tResourceFont();
            wFontTTF->MakeResourceAsTypeface(wBuffer,wFile.Length());
            if (wFontTTF->Typeface() !=nullptr) {
                tResourceFontMapIterator wIterator;
                tString wKey=tString(wFontTTF->Name());

                wIterator = m_ResourceFontMap.find(wKey);
                if (wIterator == m_ResourceFontMap.end()) {
                    m_ResourceFontMap[wKey]=wFontTTF;
                } else {
                    delete(wFontTTF);
                }
            } else {
                delete(wFontTTF);
            }
            
            //sk_sp<SkData> wData=SkData::MakeWithoutCopy(wBuffer, wFile.Length());
            return(true);
        }
        return(false);
    }

    SkTypeface* tResourceRoot::Typeface(tString sFamilyName) {
        tResourceFontMapIterator wIterator;
        wIterator = m_ResourceFontMap.find(sFamilyName);
        if (wIterator != m_ResourceFontMap.end()) {
            return(((*wIterator).second)->Typeface());
        }
        return(nullptr);
    }

    void tResourceRoot::LoadFont() {
        tString wDirectory = m_Directory + "/font";
        // Test if directory exist
        if (!std::filesystem::exists(wDirectory)) return;
        // Loop on directory and load
		for (const auto& entry : std::filesystem::directory_iterator(wDirectory.c_str())) {
			tString wStrFile=Utf16ToUtf8(entry.path().u16string());
            tFile wFile(wStrFile);
            if (wFile.Extension() == "ttf") {
                LoadFont(wStrFile);
            }
#ifdef DebugResource
            std::cout << entry.path() << std::endl;
#endif // DebugResource
        }
    }

    tResourceImage* tResourceRoot::EnsureImage(tString sKey) {
        tResourceImageMap::iterator wIterator = m_ResourceImageMap.find(sKey);
        if (wIterator != m_ResourceImageMap.end()) {
            return (*wIterator).second;
        }
        // LoadImage stores the key without the extension (FileNameWE).
        tString wFileName = sKey;
        if ((wFileName.size() < 4) || (wFileName.compare(wFileName.size() - 4, 4, ".jpg") != 0)) {
            wFileName += ".jpg";
        }
        tString wPath = m_Directory + "/jpg/" + wFileName;
        tResourceImage* wResourceImage = new tResourceImage(sKey);
        if (!wResourceImage->Load(wPath)) {
            delete wResourceImage;
            SkDebugf("Unknow Resource image : \"%s\"\n", sKey.c_str());
            return nullptr;
        }
        m_ResourceImageMap[sKey] = wResourceImage;
        return wResourceImage;
    }

    SkSize tResourceRoot::ContainerImageSize(tString sKey) {
        tResourceImage* wResourceImage = EnsureImage(sKey);
        if (wResourceImage == nullptr) {
            return(SkSize{ 0,0 });
        }
        return(wResourceImage->ContainerSize());
    }

    void tResourceRoot::PaintImage(tString sKey, SkCanvas* sCanvas, SkRect sRect) {
        tResourceImage* wResourceImage = EnsureImage(sKey);
        if (wResourceImage == nullptr) {
            return;
        }
        wResourceImage->Paint(sCanvas, sRect);
    }

    void tResourceRoot::LoadImage() {
        tString wDirectory = m_Directory + "/jpg";
        // Test if directory exist
        if (!std::filesystem::exists(wDirectory)) return;
        // Loop on directory and load
        for (const auto& entry : std::filesystem::directory_iterator(wDirectory.c_str())) {
            tFile wFile(Utf16ToUtf8(entry.path().u16string()));
            tClassString wExtention=wFile.Extension();
            if ( wExtention.Lower()== "jpg") {
                tString wKey = wFile.FileNameWE();
                tResourceImage* wResourceImage = new tResourceImage(wKey);
                m_ResourceImageMap[wKey] = wResourceImage;
                wResourceImage->Load(Utf16ToUtf8(entry.path().u16string()));
            }
    #ifdef DebugResource
            std::cout << entry.path() << std::endl;
    #endif // DebugResource
        }
    };

    void tResourceRoot::LoadImageFromData(tString sKey,sk_sp<SkData> sData){
        tResourceImageMap::iterator wIterator;
        wIterator = m_ResourceImageMap.find(sKey);
        if (wIterator == m_ResourceImageMap.end()) {
            tResourceImage* wResourceImage = new tResourceImage(sKey);
            m_ResourceImageMap[sKey] = wResourceImage;
            wResourceImage->LoadFromData(sData);
        }
    }


    void tResourceRoot::GetListOfImage(tVectorString& sVectorOfImage) {
        for (auto wResource : m_ResourceImageMap) {
            sVectorOfImage.push_back(wResource.first);
        }
    }

}
