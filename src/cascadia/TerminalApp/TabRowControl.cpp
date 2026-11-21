// Copyright (c) Microsoft Corporation.
// Licensed under the MIT license.

#include "pch.h"
#include "TabRowControl.h"

#include "TabRowControl.g.cpp"

using namespace winrt::Windows::ApplicationModel::DataTransfer;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Windows::UI::Text;

namespace winrt
{
    namespace MUX = Microsoft::UI::Xaml;
    namespace WUX = Windows::UI::Xaml;
}

namespace winrt::TerminalApp::implementation
{
    static constexpr double quakeTabHeight = 20;

    static void _setVerticalFlip(const WUX::UIElement& element, const WUX::Media::Transform& flip)
    {
        if (flip)
        {
            element.RenderTransformOrigin({ 0.5f, 0.5f });
            element.RenderTransform(flip);
        }
        else
        {
            element.ClearValue(WUX::UIElement::RenderTransformProperty());
            element.ClearValue(WUX::UIElement::RenderTransformOriginProperty());
        }
    }

    static void _updateTabItemLayout(const Controls::TabViewItem& item, const WUX::Media::Transform& flip)
    {
        const auto control = item.as<WUX::Controls::IControlProtected>();
        // Keep WinUI's tab backgrounds mirrored, but turn their contents right side up.
        for (const auto name : { L"IconBox", L"ContentPresenter" })
        {
            if (const auto part = control.GetTemplateChild(name).try_as<WUX::UIElement>())
            {
                _setVerticalFlip(part, flip);
            }
        }

        if (const auto container = control.GetTemplateChild(L"TabContainer").try_as<WUX::Controls::Grid>())
        {
            if (flip)
            {
                const auto padding = container.Padding();
                container.Padding({ padding.Left, 0, padding.Right, 0 });
            }
            else
            {
                container.ClearValue(WUX::Controls::Grid::PaddingProperty());
            }
        }

        if (const auto closeButton = control.GetTemplateChild(L"CloseButton").try_as<WUX::FrameworkElement>())
        {
            _setVerticalFlip(closeButton, flip);
            if (flip)
            {
                closeButton.Height(quakeTabHeight - 2);
            }
            else
            {
                closeButton.ClearValue(WUX::FrameworkElement::HeightProperty());
            }
        }

        if (flip)
        {
            item.MinHeight(quakeTabHeight);
        }
        else
        {
            item.ClearValue(WUX::FrameworkElement::MinHeightProperty());
        }
    }

    TabRowControl::TabRowControl()
    {
        InitializeComponent();
    }

    void TabRowControl::SetTabsInverted(bool inverted)
    {
        // XAML can return an identity transform even when RenderTransform is unset.
        if (inverted == static_cast<bool>(_tabStripFlip))
        {
            return;
        }

        if (inverted)
        {
            WUX::Media::ScaleTransform scale;
            scale.ScaleY(-1);
            _tabStripFlip = scale;
        }
        else
        {
            _tabStripFlip = nullptr;
        }

        const auto view = TabView();
        _setVerticalFlip(view, _tabStripFlip);
        _setVerticalFlip(view.TabStripHeader().as<WUX::UIElement>(), _tabStripFlip);
        _setVerticalFlip(NewTabButton(), _tabStripFlip);
        IsQuakeMode(inverted);
        for (const auto& item : view.TabItems())
        {
            _updateTabItemLayout(item.as<Controls::TabViewItem>(), _tabStripFlip);
        }
    }

    void TabRowControl::TrackTabItem(const Controls::TabViewItem& item)
    {
        if (_tabStripFlip)
        {
            _updateTabItemLayout(item, _tabStripFlip);
        }
        item.Loaded([weakThis{ get_weak() }](const IInspectable& sender, const WUX::RoutedEventArgs&) {
            if (const auto row = weakThis.get(); row && row->_tabStripFlip)
            {
                _updateTabItemLayout(sender.as<Controls::TabViewItem>(), row->_tabStripFlip);
            }
        });
    }

    // Method Description:
    // - Bound in the Xaml editor to the [+] button.
    // Arguments:
    // <unused>
    void TabRowControl::OnNewTabButtonClick(const IInspectable&, const Controls::SplitButtonClickEventArgs&)
    {
    }

    // Method Description:
    // - Bound in Drag&Drop of the Xaml editor to the [+] button.
    // Arguments:
    // <unused>
    void TabRowControl::OnNewTabButtonDrop(const IInspectable&, const winrt::Windows::UI::Xaml::DragEventArgs&)
    {
    }

    // Method Description:
    // - Bound in Drag-over of the Xaml editor to the [+] button.
    // Allows drop of 'StorageItems' which will be used as StartingDirectory
    // Arguments:
    //  - <unused>
    //  - e: DragEventArgs which hold the items
    void TabRowControl::OnNewTabButtonDragOver(const IInspectable&, const winrt::Windows::UI::Xaml::DragEventArgs& e)
    {
        // We can only handle drag/dropping StorageItems (files).
        // If the format on the clipboard is anything else, returning
        // early here will prevent the drag/drop from doing anything.
        if (!e.DataView().Contains(StandardDataFormats::StorageItems()))
        {
            return;
        }

        // Make sure to set the AcceptedOperation, so that we can later receive the path in the Drop event
        e.AcceptedOperation(DataPackageOperation::Copy);

        const auto modifiers = static_cast<uint32_t>(e.Modifiers());
        if (WI_IsFlagSet(modifiers, static_cast<uint32_t>(DragDrop::DragDropModifiers::Alt)))
        {
            e.DragUIOverride().Caption(RS_(L"DropPathTabSplit/Text"));
        }
        else if (WI_IsFlagSet(modifiers, static_cast<uint32_t>(DragDrop::DragDropModifiers::Shift)))
        {
            e.DragUIOverride().Caption(RS_(L"DropPathTabNewWindow/Text"));
        }
        else
        {
            e.DragUIOverride().Caption(RS_(L"DropPathTabRun/Text"));
        }

        // Sets if the caption is visible
        e.DragUIOverride().IsCaptionVisible(true);
        // Sets if the dragged content is visible
        e.DragUIOverride().IsContentVisible(false);
        // Sets if the glyph is visible
        e.DragUIOverride().IsGlyphVisible(false);
    }
}
