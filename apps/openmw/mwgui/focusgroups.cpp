#include "focusgroups.hpp"

namespace MWGui
{
    FocusGroup::FocusGroup(std::initializer_list<MyGUI::Widget*> widgets)
        : mIndex(0)
        , mWidgets(widgets)
    {
    }

    bool FocusGroup::prev(bool wrap)
    {
        int oldIndex = mIndex;
        int newIndex = mIndex - 1;
        if (wrap)
            mIndex = newIndex < 0 ? mWidgets.size() - 1 : newIndex;
        else
            mIndex = newIndex < 0 ? 0 : newIndex;
        return oldIndex != mIndex;
    }

    bool FocusGroup::next(bool wrap)
    {
        int maxIndex = mWidgets.size() - 1;
        int oldIndex = mIndex;
        int newIndex = mIndex + 1;
        if (wrap)
            mIndex = newIndex > maxIndex ? 0 : newIndex;
        else
            mIndex = newIndex > maxIndex ? maxIndex : newIndex;
        return oldIndex != mIndex;
    }

    MyGUI::Widget* FocusGroup::get()
    {
        return mWidgets.at(mIndex);
    }

    void FocusGroup::reset()
    {
        mIndex = 0;
    }

    FocusGroups::FocusGroups(std::initializer_list<FocusGroup> groups)
        : mIndex(0)
        , mFocusGroups(groups)
    {
    }

    bool FocusGroups::prevGroup(bool wrap)
    {
        int oldIndex = mIndex;
        int newIndex = mIndex - 1;
        if (wrap)
            mIndex = newIndex < 0 ? mFocusGroups.size() - 1 : newIndex;
        else
            mIndex = newIndex < 0 ? 0 : newIndex;
        return oldIndex != mIndex;
    }

    bool FocusGroups::nextGroup(bool wrap)
    {
        int maxIndex = mFocusGroups.size() - 1;
        int oldIndex = mIndex;
        int newIndex = mIndex + 1;
        if (wrap)
            mIndex = newIndex > maxIndex ? 0 : newIndex;
        else
            mIndex = newIndex > maxIndex ? maxIndex : newIndex;
        return oldIndex != mIndex;
    }

    bool FocusGroups::prevWidget(bool wrap)
    {
        return mFocusGroups.at(mIndex).prev(wrap);
    }

    bool FocusGroups::nextWidget(bool wrap)
    {
        return mFocusGroups.at(mIndex).next(wrap);
    }

    MyGUI::Widget* FocusGroups::getWidget()
    {
        return mFocusGroups.at(mIndex).get();
    }

    void FocusGroups::reset(bool allGroups)
    {
        mIndex = 0;
        if (allGroups)
        {
            for (auto fg : mFocusGroups)
            {
                fg.reset();
            }
        }
    }
}
