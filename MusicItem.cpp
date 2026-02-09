#include "pch.h"
#include "MusicItem.h"
#include "MusicItem.g.cpp"

namespace winrt::App1::implementation
{
    MusicItem::MusicItem(hstring const& title, hstring const& artist, hstring const& album, hstring const& duration, hstring const& filePath) :
        m_title(title), m_artist(artist), m_album(album), m_duration(duration), m_filePath(filePath)
    {
    }

    hstring MusicItem::Title() { return m_title; }
    void MusicItem::Title(hstring const& value) { m_title = value; }

    hstring MusicItem::Artist() { return m_artist; }
    void MusicItem::Artist(hstring const& value) { m_artist = value; }

    hstring MusicItem::Album() { return m_album; }
    void MusicItem::Album(hstring const& value) { m_album = value; }

    hstring MusicItem::Duration() { return m_duration; }
    void MusicItem::Duration(hstring const& value) { m_duration = value; }

    hstring MusicItem::FilePath() { return m_filePath; }
    void MusicItem::FilePath(hstring const& value) { m_filePath = value; }
}
