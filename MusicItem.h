#pragma once
#include "MusicItem.g.h"

namespace winrt::App1::implementation
{
    struct MusicItem : MusicItemT<MusicItem>
    {
        MusicItem(hstring const& title, hstring const& artist, hstring const& album, hstring const& duration, hstring const& filePath);

        hstring Title();
        void Title(hstring const& value);

        hstring Artist();
        void Artist(hstring const& value);

        hstring Album();
        void Album(hstring const& value);

        hstring Duration();
        void Duration(hstring const& value);

        hstring FilePath();
        void FilePath(hstring const& value);

    private:
        hstring m_title;
        hstring m_artist;
        hstring m_album;
        hstring m_duration;
        hstring m_filePath;
    };
}

namespace winrt::App1::factory_implementation
{
    struct MusicItem : MusicItemT<MusicItem, implementation::MusicItem>
    {
    };
}
