//= ============================================================================
// SResource Pool
/**
 * @page SkResource
 * @par
 * @par Resource for managment of Svg, Png, Ico 
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkResourcePool_hpp
#define SkResourcePool_hpp

#include "SkiaInclude.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>
#include <SkFile.hpp>
#include <SkUtf.hpp>

using namespace SkRoot;

namespace SkUI {
  ;

	// Ressource SVG ==========================================================
	class tResourceSvg : public tVirtualClass {
		private:
			tString m_Key;
			sk_sp<SkSVGDOM> m_Dom;
		public:
			tResourceSvg(tString sKey);
			~tResourceSvg();

			SkSize ContainerSize();

			tBool Load(tString sFileName);
        
            tBool LoadFromData(sk_sp<SkData> sData);
        
			void Paint(SkCanvas* sCanvas, SkRect sRect);

	};
	typedef std::map<tString,tResourceSvg*> tResourceSvgMap;


    // Ressource Image =======================================================
    class tResourceImage : public tVirtualClass {
        private:
            tString m_Key;
            sk_sp<SkImage> m_Image;
        public:
            tResourceImage(tString sKey);
            ~tResourceImage();

            SkSize ContainerSize();

            tBool Load(tString sFileName);
        
            tBool LoadFromData(sk_sp<SkData> sData);
        
            void Paint(SkCanvas* sCanvas, SkRect sRect);

    };

    typedef std::map<tString,tResourceImage*> tResourceImageMap;

    // SkFont Host ============================================================
    class tResourceFont : public tClass {
        private:
        tString m_Name;
        sk_sp<SkTypeface> m_Typeface;
        public:
        tResourceFont();
        ~tResourceFont();
        
        tString Name();

        
        void MakeResourceAsTypeface(const tChar* sResource,tSize sLength, tInt sTtcIndex = 0);
        SkTypeface* Typeface();
    };
    typedef std::map<tString,tResourceFont*> tResourceFontMap;
    typedef tResourceFontMap::iterator tResourceFontMapIterator;

        // Resource Manager ===================================================
	class tResourceRoot : public tVirtualClass {
		private:
			tString				m_Directory;
			tResourceSvgMap		m_ResourceSvgMap;
            tResourceFontMap    m_ResourceFontMap;
            tResourceImageMap   m_ResourceImageMap;

			// Map hit, or the file under Directory()/svg or Directory()/jpg.
			tResourceSvg* EnsureSvg(tString sKey);
			tResourceImage* EnsureImage(tString sKey);
 		public:
			tResourceRoot();
			~tResourceRoot();

			void Directory(tString sDirectory);
			tString Directory();

        // Svg
			SkSize ContainerSvgSize(tString sKey);

			void PaintSvg(tString sKey,SkCanvas* sCanvas, SkRect sRect);

			// Fills sPixels with sSide by sSide premultiplied BGRA, top-down.
			// Loads Directory()/svg/<key>.svg when the key is not already stored.
			// False when the file is missing. System menus rasterize; the drawn menu uses PaintSvg.
			tBool RasterSvg(tString sKey, tInt sSide, void* sPixels, tInt sRowBytes);

			// Loads every .svg file in Directory()/svg. A key already stored is replaced.
			void LoadSvg();

			// Loads every .svg file in sDirectory. A key already stored is replaced,
			// so an application can load the shared folder first and its own folder after.
			void LoadSvgFrom(tString sDirectory);

            void LoadSvgFromData(tString sKey,sk_sp<SkData> sData);

			void GetListOfSvg(tVectorString& sVectorOfSvg);
        
        //  Font
            tBool LoadFont(tString sFileName);
        
            SkTypeface* Typeface(tString sFamilyName);
        
            void LoadFont();
        
        // Image
            SkSize ContainerImageSize(tString sKey);

            void PaintImage(tString sKey,SkCanvas* sCanvas, SkRect sRect);
            
            void LoadImage();
        
            void LoadImageFromData(tString sKey,sk_sp<SkData> sData);

            void GetListOfImage(tVectorString& sVectorOfSvg);
            
	};
}

#endif
