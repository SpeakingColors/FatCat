#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>

// The three looks of the suite (Settings menu) and its fonts. Purple Soda Pop is the default, the choice is kept per product.
namespace catfx::theme
{
struct Look { juce::Colour plug, panel, line, muted, text, title, accent; };
inline Look& now() { static Look l; return l; }
inline int& index() { static int i = 0; return i; }
inline const char* const names[3] = { "Purple Soda Pop", "Neon Navy", "PurrOne charcoal" };

inline juce::Colour productAccent(const juce::String& n)      // the colour of the product's cat head
{
    if (n.containsIgnoreCase("Crusher")) return juce::Colour(0xffFF9000);
    if (n.containsIgnoreCase("Fat"))     return juce::Colour(0xffFF7BB1);
    if (n.containsIgnoreCase("Spacer"))  return juce::Colour(0xff02EBBA);
    if (n.containsIgnoreCase("bass"))    return juce::Colour(0xffCD92FE);
    return juce::Colour(0xffFFD100);
}
inline juce::File file(const juce::String& product)
{ return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Studio 87").getChildFile(product).getChildFile("look.txt"); }

inline void set(int i, const juce::String& product, bool save)
{
    using C = juce::Colour; index() = i = juce::jlimit(0, 2, i); const auto a = productAccent(product);
    now() = i == 1 ? Look { C(0xff1c1c4a), C(0xff2c2c62), C(0xff3b3b78), C(0xffa9a6c4), C(0xffe8e6e1), C(0xffe1cbf4), C(0xffffa600) }
          : i == 2 ? Look { C(0xff1e1f22), C(0xff26272b), C(0xff36383d), C(0xffa6a8ad), C(0xfff4f5f7), C(0xfff4f5f7), C(0xfff4f5f7) }
                   : Look { C(0xff101114), C(0xff1c1d22), C(0xff2b2d34), C(0xffa9adb8), C(0xfff4f5f7), C(0xffe1cbf4), a };
    if (save) { auto f = file(product); f.getParentDirectory().createDirectory(); f.replaceWithText(juce::String(i)); }
}
inline void load(const juce::String& product) { const auto f = file(product); set(f.existsAsFile() ? f.loadFileAsString().getIntValue() : 0, product, false); }

inline juce::Typeface::Ptr face(int k)
{
    static const juce::Typeface::Ptr f[3] = { juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize),
                                              juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize),
                                              juce::Typeface::createSystemTypefaceFor(BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize) };
    return f[k];
}
inline juce::FontOptions font(float size, bool bold = false) { return juce::FontOptions(face(bold ? 1 : 0)).withHeight(size * 1.24f); }   // Barlow Condensed is narrow: same reading size, a bit taller
inline juce::FontOptions mono(float size) { return juce::FontOptions(face(2)).withHeight(size); }
}
