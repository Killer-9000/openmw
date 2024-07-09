#ifndef COMPONENTS_MISC_COLOR
#define COMPONENTS_MISC_COLOR

#include <osg/Vec4f>
#include <string>

namespace Misc
{
    class Color
    {
    public:
        Color() = default;
        Color(float r, float g, float b, float a);

        float r() const { return mR; }
        float g() const { return mG; }
        float b() const { return mB; }
        float a() const { return mA; }

        std::string toString() const;

        static Color fromHex(std::string_view hex);

        std::string toHex() const;

        osg::Vec4f toVec4() const { return osg::Vec4f(mR, mG, mB, mA); }

        friend bool operator==(const Color& l, const Color& r);

    private:
        float mR = 0;
        float mG = 0;
        float mB = 0;
        float mA = 0;
    };
}

#endif // !COMPONENTS_MISC_COLOR
