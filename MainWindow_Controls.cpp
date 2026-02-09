    // 辅助函数：播放指定索引的曲目
    void MainWindow::PlayTrackAtIndex(int index)
    {
        if (index < 0 || index >= static_cast<int>(m_musicItems.Size()))
            return;

        m_currentTrackIndex = index;
        auto item = m_musicItems.GetAt(index);
        
        // 触发 ItemClick 的逻辑
        try
        {
            auto file = StorageFile::GetFileFromPathAsync(item.FilePath()).get();
            auto stream = file.OpenAsync(FileAccessMode::Read).get();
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
                auto thumbnail = file.GetThumbnailAsync(Windows::Storage::FileProperties::ThumbnailMode::MusicView, 300).get();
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
            VolumeIcon().Glyph(L"\uE767"); // 扬声器图标
        }
    }
