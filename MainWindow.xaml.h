#pragma once

#include "MusicItem.h"
#include "MainWindow.g.h"

namespace winrt::App1::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::App1::MusicItem> MusicItems();

        void Window_Loaded(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        // --- 事件处理函数 ---

        // 打开文件按钮
        winrt::fire_and_forget OpenFileButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        winrt::Windows::Foundation::IAsyncAction AddMusicFromFolder(winrt::Windows::Storage::StorageFolder folder);

        winrt::fire_and_forget MusicListView_ItemClick(
            winrt::Windows::Foundation::IInspectable const& sender, 
            winrt::Microsoft::UI::Xaml::Controls::ItemClickEventArgs const& args);

        // 播放/暂停按钮
        void PlayPauseButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        // 进度条松开 (跳转进度)
        void ProgressSlider_PointerReleased(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const& args);

        // [新增] 进度条按下 (暂停计时器更新，防止滑块抖动)
        void ProgressSlider_PointerPressed(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const& args);

        void ProgressSlider_PointerCaptureLost(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const& args);

        // 音量调节
        void VolumeSlider_ValueChanged(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args);

        // 计时器回调
        void OnTimerTick(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Windows::Foundation::IInspectable const& args);

        // 播放控制按钮
        void PreviousButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void NextButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void NavHome_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void NavMusic_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void NavVideo_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void NavQueue_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void NavPlaylists_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void ShuffleButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void RepeatButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void VolumeIcon_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        // 设置与导航
        void SettingsNavButton_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        winrt::fire_and_forget AddMusicFolder_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void RemoveMusicFolder_Click(
            winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

    private:
        winrt::Windows::Foundation::IAsyncAction PlayTrackAtIndex(int index);
        void SaveMusicFolders();
        void LoadMusicFolders();
        winrt::Windows::Foundation::IAsyncAction ScanAllFolders();
        void UpdateNavUI(winrt::Microsoft::UI::Xaml::Controls::Button const& selectedButton);
        winrt::Windows::Foundation::IAsyncAction AddMusicFolderAsync();
        
        winrt::Microsoft::UI::Xaml::DispatcherTimer m_timer{ nullptr };
        bool m_isPlaying{ false };
        bool m_isSeeking{ false }; // 标记是否正在拖拽进度条
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::App1::MusicItem> m_musicItems{ nullptr };
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_musicFolders{ nullptr };
        
        // 播放控制状态
        int m_currentTrackIndex{ -1 };
        bool m_isShuffleEnabled{ false };
        bool m_isRepeatEnabled{ false };
        bool m_isMuted{ false };
        double m_volumeBeforeMute{ 50.0 };
        winrt::Microsoft::UI::Xaml::Controls::Button m_currentSelectedButton{ nullptr };
    };
}

namespace winrt::App1::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}