#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include <shobjidl.h>
#include <microsoft.ui.xaml.window.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.Storage.FileProperties.h>
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Microsoft.UI.Xaml.Media.Animation.h>
#include <random>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Windows::Storage;
using namespace Windows::Storage::Pickers;

namespace winrt::App1::implementation
{
    MainWindow::MainWindow()
    {
        InitializeComponent();
        
        // Extend content into title bar
        ExtendsContentIntoTitleBar(true);
        SetTitleBar(AppTitleBar());

        // Initialize collections
        m_musicItems = winrt::single_threaded_observable_vector<winrt::App1::MusicItem>();
        m_musicFolders = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        MusicFolderItemsControl().ItemsSource(m_musicFolders);

        // Initialize timer
        m_timer = DispatcherTimer();
        m_timer.Interval(std::chrono::seconds(1));
        m_timer.Tick({ this, &MainWindow::OnTimerTick });

        // 使用 AddHandler 绑定进度条事件，设置 handledEventsToo=true 以捕获被 Slider 内部控件拦截的事件
        auto strong_this{ get_strong() };
        ProgressSlider().AddHandler(UIElement::PointerPressedEvent(), winrt::box_value(winrt::Microsoft::UI::Xaml::Input::PointerEventHandler(strong_this.get(), &MainWindow::ProgressSlider_PointerPressed)), true);
        ProgressSlider().AddHandler(UIElement::PointerReleasedEvent(), winrt::box_value(winrt::Microsoft::UI::Xaml::Input::PointerEventHandler(strong_this.get(), &MainWindow::ProgressSlider_PointerReleased)), true);
        ProgressSlider().AddHandler(UIElement::PointerCaptureLostEvent(), winrt::box_value(winrt::Microsoft::UI::Xaml::Input::PointerEventHandler(strong_this.get(), &MainWindow::ProgressSlider_PointerCaptureLost)), true);
    }

    void MainWindow::Window_Loaded(IInspectable const&, RoutedEventArgs const&)
    {
        // 加载已保存的文件夹并扫描
        LoadMusicFolders();
        ScanAllFolders();

        // 设置默认选中状态
        UpdateNavUI(NavMusic());
    }

    winrt::Windows::Foundation::Collections::IObservableVector<winrt::App1::MusicItem> MainWindow::MusicItems()
    {
        return m_musicItems;
    }

    fire_and_forget MainWindow::OpenFileButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        co_await AddMusicFolderAsync();
    }

    Windows::Foundation::IAsyncAction MainWindow::AddMusicFromFolder(StorageFolder folder)
    {
        auto strong_this{ get_strong() };
        
        auto items = co_await folder.GetItemsAsync();
        for (auto const& item : items)
        {
            if (item.IsOfType(StorageItemTypes::Folder))
            {
                co_await AddMusicFromFolder(item.as<StorageFolder>());
            }
            else if (item.IsOfType(StorageItemTypes::File))
            {
                auto file = item.as<StorageFile>();
                auto type = file.FileType();
                if (type == L".mp3" || type == L".wav" || type == L".wma" || type == L".m4a" || type == L".flac")
                {
                    // Read properties
                    auto props = co_await file.Properties().GetMusicPropertiesAsync();
                    
                    hstring title = props.Title();
                    if (title.empty()) title = file.DisplayName();
                    
                    hstring artist = props.Artist();
                    if (artist.empty()) artist = L"Unknown Artist";
                    
                    hstring album = props.Album();
                    if (album.empty()) album = L"Unknown Album";

                    auto duration = props.Duration();
                    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
                    std::wstring durationStr = std::to_wstring(seconds / 60) + L":" + (seconds % 60 < 10 ? L"0" : L"") + std::to_wstring(seconds % 60);

                    auto musicItem = winrt::make<MusicItem>(title, artist, album, durationStr.c_str(), file.Path());
                    m_musicItems.Append(musicItem);
                }
            }
        }
    }

    fire_and_forget MainWindow::MusicListView_ItemClick(IInspectable const&, Microsoft::UI::Xaml::Controls::ItemClickEventArgs const& args)
    {
        auto strong_this{ get_strong() };
        auto clickedItem = args.ClickedItem().as<App1::MusicItem>();
        
        if (clickedItem)
        {
             // Find index of clicked item
             for (uint32_t i = 0; i < m_musicItems.Size(); i++)
             {
                 if (m_musicItems.GetAt(i).FilePath() == clickedItem.FilePath())
                 {
                     m_currentTrackIndex = static_cast<int>(i);
                     break;
                 }
             }

             auto file = co_await StorageFile::GetFileFromPathAsync(clickedItem.FilePath());
             auto stream = co_await file.OpenAsync(FileAccessMode::Read);
             MediaPlayerElementControl().Source(Windows::Media::Core::MediaSource::CreateFromStream(stream, file.ContentType()));
             MediaPlayerElementControl().MediaPlayer().Play();

             m_isPlaying = true;
             PlayPauseIcon().Glyph(L"\uE769"); // Pause icon
             m_timer.Start();

             // Enable buttons
             ProgressSlider().IsEnabled(true);
             if (m_currentTrackIndex > 0) PreviousButton().IsEnabled(true);
             if (m_currentTrackIndex < static_cast<int>(m_musicItems.Size()) - 1) NextButton().IsEnabled(true);

             TrackTitleText().Text(clickedItem.Title());
             TrackArtistText().Text(clickedItem.Artist());

             // Extract Album Art
             try
             {
                 auto thumbnail = co_await file.GetThumbnailAsync(Windows::Storage::FileProperties::ThumbnailMode::MusicView, 300);
                 if (thumbnail)
                 {
                     Microsoft::UI::Xaml::Media::Imaging::BitmapImage bitmapImage;
                     bitmapImage.SetSource(thumbnail);
                     AlbumArtImage().Source(bitmapImage);
                 }
                 else
                 {
                     AlbumArtImage().Source(nullptr);
                 }
             }
             catch (...)
             {
                 AlbumArtImage().Source(nullptr);
             }
        }
    }

    void MainWindow::PlayPauseButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_isPlaying)
        {
            MediaPlayerElementControl().MediaPlayer().Pause();
            PlayPauseIcon().Glyph(L"\uE768"); // Play icon
            m_timer.Stop();
        }
        else
        {
            MediaPlayerElementControl().MediaPlayer().Play();
            PlayPauseIcon().Glyph(L"\uE769"); // Pause icon
            m_timer.Start();
        }
        m_isPlaying = !m_isPlaying;
    }

    void MainWindow::ProgressSlider_PointerReleased(IInspectable const&, Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const&)
    {
        try
        {
            auto player = MediaPlayerElementControl().MediaPlayer();
            if (!player)
            {
                m_isSeeking = false;
                return;
            }
                
            auto session = player.PlaybackSession();
            if (!session)
            {
                m_isSeeking = false;
                return;
            }
                
            if (session.CanSeek())
            {
                double value = ProgressSlider().Value();
                auto duration = session.NaturalDuration();
                
                // 计算新位置（TimeSpan的单位是100纳秒刻度）
                auto durationTicks = duration.count();
                auto newPositionTicks = static_cast<int64_t>(durationTicks * (value / 100.0));
                winrt::Windows::Foundation::TimeSpan newPosition{ newPositionTicks };
                
                // 先执行seek，再重置标志
                session.Position(newPosition);
            }
        }
        catch (...)
        {
            // 忽略seek错误
        }
        
        // 最后才重置seeking标志，确保seek操作完成
        m_isSeeking = false;
    }

    void MainWindow::ProgressSlider_PointerPressed(IInspectable const&, Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const&)
    {
        m_isSeeking = true;
    }

    void MainWindow::ProgressSlider_PointerCaptureLost(IInspectable const&, Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const&)
    {
        m_isSeeking = false;
    }

    void MainWindow::VolumeSlider_ValueChanged(IInspectable const&, Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
    {
        if (MediaPlayerElementControl().MediaPlayer())
        {
            MediaPlayerElementControl().MediaPlayer().Volume(args.NewValue() / 100.0);
        }
    }

    void MainWindow::OnTimerTick(IInspectable const&, IInspectable const&)
    {
        if (m_isPlaying && !m_isSeeking && MediaPlayerElementControl().MediaPlayer().PlaybackSession())
        {
            auto session = MediaPlayerElementControl().MediaPlayer().PlaybackSession();
            auto position = session.Position();
            auto duration = session.NaturalDuration();

            if (duration.count() > 0)
            {
                double percent = (double)position.count() / duration.count() * 100.0;
                ProgressSlider().Value(percent);
                
                // Format time string
                auto posSeconds = std::chrono::duration_cast<std::chrono::seconds>(position).count();
                auto durSeconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
                
                std::wstring posString = std::to_wstring(posSeconds / 60) + L":" + (posSeconds % 60 < 10 ? L"0" : L"") + std::to_wstring(posSeconds % 60);
                std::wstring durString = std::to_wstring(durSeconds / 60) + L":" + (durSeconds % 60 < 10 ? L"0" : L"") + std::to_wstring(durSeconds % 60);

                CurrentTimeText().Text(posString);
                TotalTimeText().Text(durString);
                
                // Update new combined display if it exists (for safety, though we know it's in XAML)
                try {
                    CurrentTimeDisplay().Text(posString + L" / " + durString);
                } catch (...) {}
            }
        }
    }

    // 辅助函数：播放指定索引的曲目
    Windows::Foundation::IAsyncAction MainWindow::PlayTrackAtIndex(int index)
    {
        auto strong_this{ get_strong() };

        if (index < 0 || index >= static_cast<int>(m_musicItems.Size()))
            co_return;

        m_currentTrackIndex = index;
        auto item = m_musicItems.GetAt(index);
        
        // 触发类似 ItemClick 的逻辑
        try
        {
            auto file = co_await StorageFile::GetFileFromPathAsync(item.FilePath());
            auto stream = co_await file.OpenAsync(FileAccessMode::Read);
            MediaPlayerElementControl().Source(Windows::Media::Core::MediaSource::CreateFromStream(stream, file.ContentType()));
            MediaPlayerElementControl().MediaPlayer().Play();

            m_isPlaying = true;
            PlayPauseIcon().Glyph(L"\uE769");
            m_timer.Start();

            ProgressSlider().IsEnabled(true);
            PreviousButton().IsEnabled(m_currentTrackIndex > 0 || m_isRepeatEnabled);
            NextButton().IsEnabled(m_currentTrackIndex < static_cast<int>(m_musicItems.Size()) - 1 || m_isRepeatEnabled);

            TrackTitleText().Text(item.Title());
            TrackArtistText().Text(item.Artist());

            // Album Art
            try
            {
                auto thumbnail = co_await file.GetThumbnailAsync(Windows::Storage::FileProperties::ThumbnailMode::MusicView, 300);
                if (thumbnail)
                {
                    Microsoft::UI::Xaml::Media::Imaging::BitmapImage bitmapImage;
                    bitmapImage.SetSource(thumbnail);
                    AlbumArtImage().Source(bitmapImage);
                }
                else
                {
                    AlbumArtImage().Source(nullptr);
                }
            }
            catch (...)
            {
                AlbumArtImage().Source(nullptr);
            }
        }
        catch (...)
        {
        }
    }

    void MainWindow::PreviousButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto strong_this{ get_strong() };
        if (m_currentTrackIndex <= 0)
        {
            if (m_isRepeatEnabled)
            {
                PlayTrackAtIndex(static_cast<int>(m_musicItems.Size()) - 1);
            }
            return;
        }
        PlayTrackAtIndex(m_currentTrackIndex - 1);
    }

    void MainWindow::NextButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_currentTrackIndex >= static_cast<int>(m_musicItems.Size()) - 1)
        {
            if (m_isRepeatEnabled)
            {
                PlayTrackAtIndex(0);
            }
            return;
        }

        if (m_isShuffleEnabled)
        {
            // 随机选择下一首（避免选中当前曲目）
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> dis(0, static_cast<int>(m_musicItems.Size()) - 1);
            
            int nextIndex;
            do {
                nextIndex = dis(gen);
            } while (nextIndex == m_currentTrackIndex && m_musicItems.Size() > 1);
            
            PlayTrackAtIndex(nextIndex);
        }
        else
        {
            PlayTrackAtIndex(m_currentTrackIndex + 1);
        }
    }

    void MainWindow::ShuffleButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        m_isShuffleEnabled = !m_isShuffleEnabled;
        
        // 更新按钮视觉状态
        if (m_isShuffleEnabled)
        {
            ShuffleIcon().Foreground(Microsoft::UI::Xaml::Media::SolidColorBrush(Microsoft::UI::Colors::CornflowerBlue()));
        }
        else
        {
            auto brush = Microsoft::UI::Xaml::Media::SolidColorBrush();
            brush.Color(Microsoft::UI::ColorHelper::FromArgb(255, 85, 85, 85));
            ShuffleIcon().Foreground(brush);
        }
    }

    void MainWindow::RepeatButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        m_isRepeatEnabled = !m_isRepeatEnabled;
        
        // 更新按钮视觉状态和启用状态
        if (m_isRepeatEnabled)
        {
            RepeatIcon().Foreground(Microsoft::UI::Xaml::Media::SolidColorBrush(Microsoft::UI::Colors::CornflowerBlue()));
            PreviousButton().IsEnabled(true);
            NextButton().IsEnabled(true);
        }
        else
        {
            auto brush = Microsoft::UI::Xaml::Media::SolidColorBrush();
            brush.Color(Microsoft::UI::ColorHelper::FromArgb(255, 85, 85, 85));
            RepeatIcon().Foreground(brush);
            
            // 重新检查边界
            if (m_currentTrackIndex >= 0)
            {
                PreviousButton().IsEnabled(m_currentTrackIndex > 0);
                NextButton().IsEnabled(m_currentTrackIndex < static_cast<int>(m_musicItems.Size()) - 1);
            }
        }
    }

    void MainWindow::VolumeIcon_Click(IInspectable const&, RoutedEventArgs const&)
    {
        m_isMuted = !m_isMuted;
        
        if (m_isMuted)
        {
            // 静音
            m_volumeBeforeMute = VolumeSlider().Value();
            VolumeSlider().Value(0);
            VolumeIcon().Glyph(L"\uE74F"); // 静音图标
        }
        else
        {
            // 恢复音量
            VolumeSlider().Value(m_volumeBeforeMute);
        }
    }

    // 设置与导航
    void MainWindow::UpdateNavUI(Microsoft::UI::Xaml::Controls::Button const& selectedButton)
    {
        if (m_currentSelectedButton == selectedButton) return;
        m_currentSelectedButton = selectedButton;

        auto selectedBrush = Microsoft::UI::Xaml::Media::SolidColorBrush();
        selectedBrush.Color(Microsoft::UI::ColorHelper::FromArgb(255, 243, 243, 243)); // #f3f3f3

        // 整理所有侧边栏按钮（不含设置，位置不同）
        std::vector<Microsoft::UI::Xaml::Controls::Button> navButtons = {
            NavHome(), NavMusic(), NavVideo(), NavQueue(), NavPlaylists()
        };

        // 统一更新背景
        for (auto const& btn : navButtons)
        {
            btn.Background(selectedButton == btn ? selectedBrush : nullptr);
        }
        SettingsNavButton().Background(selectedButton == SettingsNavButton() ? selectedBrush : nullptr);

        // 隐藏所有面板
        HomePanel().Visibility(Visibility::Collapsed);
        EmptyStatePanel().Visibility(Visibility::Collapsed);
        MediaContentPanel().Visibility(Visibility::Collapsed);
        VideoPanel().Visibility(Visibility::Collapsed);
        QueuePanel().Visibility(Visibility::Collapsed);
        PlaylistsPanel().Visibility(Visibility::Collapsed);
        SettingsPanel().Visibility(Visibility::Collapsed);

        // 通过 Transform 计算并平滑移动指示器
        auto transform = selectedButton.TransformToVisual(NavigationPanel());
        Windows::Foundation::Point point = transform.TransformPoint({ 0, 0 });
        
        // 目标位置 Y：按钮顶部 Y + (按钮高度 40 - 指示器高度 16) / 2 = 按钮顶部 + 12
        double targetY = point.Y + 12;
        
        // 使用 Storyboard 驱动平滑动画
        Microsoft::UI::Xaml::Media::Animation::Storyboard storyboard;
        Microsoft::UI::Xaml::Media::Animation::DoubleAnimation animation;
        animation.To(targetY);
        animation.Duration(winrt::Microsoft::UI::Xaml::Duration{ std::chrono::milliseconds(250) });
        animation.EasingFunction(Microsoft::UI::Xaml::Media::Animation::CubicEase());
        
        Microsoft::UI::Xaml::Media::Animation::Storyboard::SetTarget(animation, NavIndicatorTransform());
        Microsoft::UI::Xaml::Media::Animation::Storyboard::SetTargetProperty(animation, L"TranslateY");
        
        storyboard.Children().Append(animation);
        storyboard.Begin();
    }

    void MainWindow::NavHome_Click(IInspectable const&, RoutedEventArgs const&)
    {
        UpdateNavUI(NavHome());
        HomePanel().Visibility(Visibility::Visible);
    }

    void MainWindow::NavMusic_Click(IInspectable const&, RoutedEventArgs const&)
    {
        UpdateNavUI(NavMusic());
        if (m_musicItems.Size() > 0)
        {
            MediaContentPanel().Visibility(Visibility::Visible);
        }
        else
        {
            EmptyStatePanel().Visibility(Visibility::Visible);
        }
    }

    void MainWindow::NavVideo_Click(IInspectable const&, RoutedEventArgs const&)
    {
        UpdateNavUI(NavVideo());
        VideoPanel().Visibility(Visibility::Visible);
    }

    void MainWindow::NavQueue_Click(IInspectable const&, RoutedEventArgs const&)
    {
        UpdateNavUI(NavQueue());
        QueuePanel().Visibility(Visibility::Visible);
    }

    void MainWindow::NavPlaylists_Click(IInspectable const&, RoutedEventArgs const&)
    {
        UpdateNavUI(NavPlaylists());
        PlaylistsPanel().Visibility(Visibility::Visible);
    }

    void MainWindow::SettingsNavButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        UpdateNavUI(SettingsNavButton());
        SettingsPanel().Visibility(Visibility::Visible);
    }

    fire_and_forget MainWindow::AddMusicFolder_Click(IInspectable const&, RoutedEventArgs const&)
    {
        co_await AddMusicFolderAsync();
    }

    Windows::Foundation::IAsyncAction MainWindow::AddMusicFolderAsync()
    {
        auto strong_this{ get_strong() };
        FolderPicker folderPicker;
        folderPicker.SuggestedStartLocation(PickerLocationId::MusicLibrary);
        folderPicker.FileTypeFilter().Append(L"*");

        auto windowNative{ this->try_as<::IWindowNative>() };
        HWND hwnd{ 0 };
        if (windowNative) windowNative->get_WindowHandle(&hwnd);
        if (hwnd)
        {
            auto initializeWithWindow{ folderPicker.as<::IInitializeWithWindow>() };
            initializeWithWindow->Initialize(hwnd);
        }

        StorageFolder folder = co_await folderPicker.PickSingleFolderAsync();
        if (folder)
        {
            hstring path = folder.Path();
            // 检查重复
            bool exists = false;
            for (auto const& item : m_musicFolders)
            {
                if (winrt::unbox_value<hstring>(item) == path) { exists = true; break; }
            }

            if (!exists)
            {
                m_musicFolders.Append(winrt::box_value(path));
                SaveMusicFolders();
                co_await ScanAllFolders();
            }
        }
    }

    void MainWindow::RemoveMusicFolder_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto button = sender.as<Microsoft::UI::Xaml::Controls::Button>();
        auto pathToRemove = winrt::unbox_value<hstring>(button.Tag());

        for (uint32_t i = 0; i < m_musicFolders.Size(); i++)
        {
            if (winrt::unbox_value<hstring>(m_musicFolders.GetAt(i)) == pathToRemove)
            {
                m_musicFolders.RemoveAt(i);
                break;
            }
        }
        SaveMusicFolders();
        ScanAllFolders(); // 重新扫描剩余文件夹以更新列表
    }

    void MainWindow::SaveMusicFolders()
    {
        auto settings = Windows::Storage::ApplicationData::Current().LocalSettings();
        std::wstring paths;
        for (auto const& item : m_musicFolders)
        {
            paths += winrt::unbox_value<hstring>(item).c_str();
            paths += L"|";
        }
        settings.Values().Insert(L"MusicFolders", winrt::box_value(paths));
    }

    void MainWindow::LoadMusicFolders()
    {
        auto settings = Windows::Storage::ApplicationData::Current().LocalSettings();
        auto value = settings.Values().Lookup(L"MusicFolders");
        if (value)
        {
            std::wstring paths = winrt::unbox_value<hstring>(value).c_str();
            size_t start = 0;
            size_t end = paths.find(L"|");
            while (end != std::wstring::npos)
            {
                m_musicFolders.Append(winrt::box_value(paths.substr(start, end - start).c_str()));
                start = end + 1;
                end = paths.find(L"|", start);
            }
        }
    }

    Windows::Foundation::IAsyncAction MainWindow::ScanAllFolders()
    {
        auto strong_this{ get_strong() };
        m_musicItems.Clear();

        for (auto const& item : m_musicFolders)
        {
            try
            {
                hstring path = winrt::unbox_value<hstring>(item);
                StorageFolder folder = co_await StorageFolder::GetFolderFromPathAsync(path);
                if (folder)
                {
                    co_await AddMusicFromFolder(folder);
                }
            } catch (...) {}
        }

        // 更新 UI 状态
        if (m_musicItems.Size() > 0)
        {
            if (SettingsPanel().Visibility() == Visibility::Collapsed)
            {
                EmptyStatePanel().Visibility(Visibility::Collapsed);
                MediaContentPanel().Visibility(Visibility::Visible);
            }
        }
        else if (SettingsPanel().Visibility() == Visibility::Collapsed)
        {
            EmptyStatePanel().Visibility(Visibility::Visible);
            MediaContentPanel().Visibility(Visibility::Collapsed);
        }
        co_return;
    }
}