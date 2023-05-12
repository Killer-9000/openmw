#ifndef MWGUI_FOCUSGROUP_H
#define MWGUI_FOCUSGROUP_H

#include <MyGUI_Widget.h>

namespace MWGui
{
    class FocusGroup
    {
    public:
        FocusGroup(std::initializer_list<MyGUI::Widget*> widgets);

        bool prev(bool wrap);
        bool next(bool wrap);

        MyGUI::Widget* get();

        void reset();

    private:
        int mIndex;
        std::vector<MyGUI::Widget*> mWidgets;
    };

    class FocusGroups
    {
    public:
        FocusGroups()
            : mIndex(0)
        {
        }
        FocusGroups(std::initializer_list<FocusGroup> groups);

        bool prevGroup(bool wrap);
        bool nextGroup(bool wrap);
        bool prevWidget(bool wrap);
        bool nextWidget(bool wrap);

        MyGUI::Widget* getWidget();

        void reset(bool allGroups);

    private:
        int mIndex;
        std::vector<FocusGroup> mFocusGroups;
    };
}

#endif
