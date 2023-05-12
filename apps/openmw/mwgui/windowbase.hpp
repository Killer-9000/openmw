#ifndef MWGUI_WINDOW_BASE_H
#define MWGUI_WINDOW_BASE_H

#include "focusgroups.hpp"
#include "layout.hpp"

namespace MWWorld
{
    class Ptr;
}

namespace MWGui
{
    class DragAndDrop;

    class WindowBase : public Layout
    {
    public:
        WindowBase(std::string_view parLayout);

        virtual MyGUI::Widget* getDefaultKeyFocus() { return nullptr; }

        // Events
        typedef MyGUI::delegates::CMultiDelegate1<WindowBase*> EventHandle_WindowBase;

        /// Open this object in the GUI, for windows that support it
        virtual void setPtr(const MWWorld::Ptr& ptr) {}

        /// Called every frame if the window is in an active GUI mode
        virtual void onFrame(float duration) {}

        /// Notify that window has been made visible
        virtual void onOpen() {}
        /// Notify that window has been hidden
        virtual void onClose() {}
        /// Gracefully exits the window
        virtual bool exit() { return true; }
        /// Sets the visibility of the window
        void setVisible(bool visible) override;
        /// Returns the visibility state of the window
        bool isVisible();

        void center();

        /// Clear any state specific to the running game
        virtual void clear() {}

        /// Move focus to the previous focus group.
        /// Returns true if the new focus group is different.
        virtual bool prevGroup() { return true; }
        /// Move focus to the next focus group.
        /// Returns true if the new focus group is different.
        virtual bool nextGroup() { return true; }
        /// Move focus to the previous widget in the focus group.
        /// Returns true if the new focused widget is different.
        virtual bool prevWidget() { return true; }
        /// Move focus to the next widget in the focus group.
        /// Returns true if the new focused widget is different.
        virtual bool nextWidget() { return true; }
        /// Returns true if the object uses FocusGroups
        virtual bool useGroups() { return false; }
        /// Returns the current widget of the current FocusGroup.
        virtual MyGUI::Widget* getFocusWidget() { return nullptr; }
        /// Reset focus groups for this window.
        virtual void resetFocusGroups(bool allGroups) { mFocusGroups.reset(allGroups); }

        /// Called when GUI viewport changes size
        virtual void onResChange(int width, int height) {}

        virtual void onDeleteCustomData(const MWWorld::Ptr& ptr) {}

    protected:
        virtual void onTitleDoubleClicked();

        MWGui::FocusGroups mFocusGroups;

    private:
        void onDoubleClick(MyGUI::Widget* _sender);
    };

    /*
     * "Modal" windows cause the rest of the interface to be inaccessible while they are visible
     */
    class WindowModal : public WindowBase
    {
    public:
        WindowModal(const std::string& parLayout);
        void onOpen() override;
        void onClose() override;
    };

    /// A window that cannot be the target of a drag&drop action.
    /// When hovered with a drag item, the window will become transparent and allow click-through.
    class NoDrop
    {
    public:
        NoDrop(DragAndDrop* drag, MyGUI::Widget* widget);

        void onFrame(float dt);
        virtual void setAlpha(float alpha);
        virtual ~NoDrop() = default;

    private:
        MyGUI::Widget* mWidget;
        DragAndDrop* mDrag;
        bool mTransparent;
    };

    class BookWindowBase : public WindowBase
    {
    public:
        BookWindowBase(std::string_view parLayout);

    protected:
        float adjustButton(std::string_view name);
    };
}

#endif
