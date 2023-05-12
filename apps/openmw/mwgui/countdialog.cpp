#include "countdialog.hpp"

#include <MyGUI_Button.h>
#include <MyGUI_RenderManager.h>
#include <MyGUI_ScrollBar.h>

#include <components/widgets/numericeditbox.hpp>

#include "../mwbase/environment.hpp"
#include "../mwbase/windowmanager.hpp"

namespace MWGui
{
    CountDialog::CountDialog()
        : WindowModal("openmw_count_window.layout")
    {
        getWidget(mSlider, "CountSlider");
        getWidget(mItemEdit, "ItemEdit");
        getWidget(mItemText, "ItemText");
        getWidget(mLabelText, "LabelText");
        getWidget(mOkButton, "OkButton");
        getWidget(mCancelButton, "CancelButton");

        mFocusGroups = FocusGroups{
            { mItemEdit },
            { mSlider },
            { mOkButton, mCancelButton },
        };

        mCancelButton->eventMouseButtonClick += MyGUI::newDelegate(this, &CountDialog::onCancelButtonClicked);
        mOkButton->eventMouseButtonClick += MyGUI::newDelegate(this, &CountDialog::onOkButtonClicked);
        mItemEdit->eventValueChanged += MyGUI::newDelegate(this, &CountDialog::onEditValueChanged);
        mSlider->eventScrollChangePosition += MyGUI::newDelegate(this, &CountDialog::onSliderMoved);
        // make sure we read the enter key being pressed to accept multiple items
        mItemEdit->eventEditSelectAccept += MyGUI::newDelegate(this, &CountDialog::onEnterKeyPressed);
    }

    void CountDialog::openCountDialog(const std::string& item, const std::string& message, const int maxCount)
    {
        setVisible(true);

        mLabelText->setCaptionWithReplacing(message);

        MyGUI::IntSize viewSize = MyGUI::RenderManager::getInstance().getViewSize();

        mSlider->setScrollRange(maxCount);
        mItemText->setCaption(item);

        int width = std::max(mItemText->getTextSize().width + 160, 320);
        setCoord(viewSize.width / 2 - width / 2, viewSize.height / 2 - mMainWidget->getHeight() / 2, width,
            mMainWidget->getHeight());

        // by default, the text edit field has the focus of the keyboard
        MWBase::Environment::get().getWindowManager()->setKeyFocusWidget(mItemEdit);

        mSlider->setScrollPosition(maxCount - 1);

        mItemEdit->setMinValue(1);
        mItemEdit->setMaxValue(maxCount);
        mItemEdit->setValue(maxCount);
    }

    void CountDialog::onCancelButtonClicked(MyGUI::Widget* _sender)
    {
        setVisible(false);
        mFocusGroups.reset(true);
    }

    void CountDialog::onOkButtonClicked(MyGUI::Widget* _sender)
    {
        eventOkClicked(nullptr, mSlider->getScrollPosition() + 1);
        mFocusGroups.reset(true);
        setVisible(false);
    }

    // essentially duplicating what the OK button does if user presses
    // Enter key
    void CountDialog::onEnterKeyPressed(MyGUI::EditBox* _sender)
    {
        eventOkClicked(nullptr, mSlider->getScrollPosition() + 1);
        setVisible(false);

        // To do not spam onEnterKeyPressed() again and again
        MWBase::Environment::get().getWindowManager()->injectKeyRelease(MyGUI::KeyCode::None);
    }

    void CountDialog::onEditValueChanged(int value)
    {
        mSlider->setScrollPosition(value - 1);
    }

    void CountDialog::onSliderMoved(MyGUI::ScrollBar* _sender, size_t _position)
    {
        mItemEdit->setValue(_position + 1);
    }

    bool CountDialog::prevGroup()
    {
        bool changed = mFocusGroups.prevGroup(true);
        if (changed)
        {
            MWBase::Environment::get().getWindowManager()->setKeyFocusWidget(mFocusGroups.getWidget());
        }
        return changed;
    }
    bool CountDialog::nextGroup()
    {
        bool changed = mFocusGroups.nextGroup(true);
        if (changed)
        {
            MWBase::Environment::get().getWindowManager()->setKeyFocusWidget(mFocusGroups.getWidget());
        }
        return changed;
    }
    bool CountDialog::prevWidget()
    {
        if (mFocusGroups.getWidget() == mSlider)
        {
            auto value = mSlider->getScrollPosition() - 1;
            mSlider->setScrollPosition(value < 0 ? 0 : value);
            mItemEdit->setValue(mSlider->getScrollPosition() + 1);
            return true;
        }
        bool changed = mFocusGroups.prevWidget(true);
        if (changed)
        {
            MWBase::Environment::get().getWindowManager()->setKeyFocusWidget(mFocusGroups.getWidget());
        }
        return changed;
    }
    bool CountDialog::nextWidget()
    {
        if (mFocusGroups.getWidget() == mSlider)
        {
            auto value = mSlider->getScrollPosition() + 1;
            auto maxValue = mSlider->getScrollRange() - 1;
            mSlider->setScrollPosition(value > maxValue ? maxValue : value);
            mItemEdit->setValue(mSlider->getScrollPosition() + 1);
            return true;
        }
        bool changed = mFocusGroups.nextWidget(true);
        if (changed)
        {
            MWBase::Environment::get().getWindowManager()->setKeyFocusWidget(mFocusGroups.getWidget());
        }
        return changed;
    }
    bool CountDialog::useGroups()
    {
        return true;
    }
    MyGUI::Widget* CountDialog::getFocusWidget()
    {
        return mFocusGroups.getWidget();
    }
}
