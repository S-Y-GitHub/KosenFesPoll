#pragma once

#include "Util.hpp"

class WorkInfoEditorScene : public App::Scene {
 public:
  WorkInfoEditorScene(const InitData& init)
      : IScene(init),
        m_table(Array<double>{TitleWidth, DescriptionWidth, ThumbnailPathWidth,
                              VideoPathWidth, AudioPathWidth},
                SimpleTable::Style{.cellHeight = CellHeight,
                                   .variableWidth = false}) {
    Array<String> columnNames = {U"作品名", U"説明", U"サムネイル", U"動画",
                                 U"音声"};
    m_table.push_back_row(
        columnNames, Array<int32>(columnNames.size(), TextAlignmentCenter));
    m_table.setRowBackgroundColor(0, ColorF{0.9});

    Array<int32> textAlignments{TextAlignmentLeft, TextAlignmentLeft,
                                TextAlignmentLeft, TextAlignmentLeft,
                                TextAlignmentLeft};
    for (const auto& [idx, workInfo] : Indexed(getData().workInfoList)) {
      Array<String> texts{workInfo.title, workInfo.description,
                          workInfo.thumbnailPath, workInfo.videoPath,
                          workInfo.audioPath};
      m_table.push_back_row(texts, textAlignments);
    }

    m_table.push_back_row(textAlignments);
  }

  void update() override {
    if (MouseL.down()) {
      const Optional<Point> nextActiveIndex =
          m_table.cellIndex(TableTopLeft, Cursor::PosF());
      if (nextActiveIndex != m_activeIndex) {
        m_activeIndex = nextActiveIndex;

        if (m_activeIndex) {
          m_textEditState = TextEditState{m_table.getItem(*m_activeIndex).text};
          m_textEditState.cursorPos = m_textEditState.text.length();
          m_textEditState.active = true;
          MouseL.clearInput();
        }
      }
    }

    m_table.draw(TableTopLeft);

    if (m_activeIndex && m_activeIndex->y != 0) {
      const RectF cellRegion = m_table.cellRegion(TableTopLeft, *m_activeIndex);

      if (SimpleGUI::TextBox(m_textEditState, cellRegion.pos, cellRegion.w)) {
        m_table.setText(*m_activeIndex, m_textEditState.text);
      }

      if (1 < m_activeIndex->y && KeyUp.down()) {
        m_activeIndex = m_activeIndex->withY(m_activeIndex->y - 1);
      }
      if (m_activeIndex->y + 1 < m_table.rows() && KeyDown.down()) {
        m_activeIndex = m_activeIndex->withY(m_activeIndex->y + 1);
      }
      if (0 < m_activeIndex->x && KeyLeft.down()) {
        m_activeIndex = m_activeIndex->withX(m_activeIndex->x - 1);
      }
      if (m_activeIndex->x + 1 < m_table.columns() && KeyRight.down()) {
        m_activeIndex = m_activeIndex->withX(m_activeIndex->x + 1);
      }
    }

    if (SimpleGUI::ButtonAt(U"確定", SubmitButtonCenter, unspecified, true)) {
      Array<WorkInfo> workInfoList;
      HashSet<String> titleSet;
      bool ok = true;

      for (int32 i = 1; i < m_table.rows(); ++i) {
        String title = m_table.getItem(Point{0, i}).text;
        String description = m_table.getItem(Point{1, i}).text;
        FilePath thumbnailPath = m_table.getItem(Point{2, i}).text;
        FilePath videoPath = m_table.getItem(Point{3, i}).text;
        FilePath audioPath = m_table.getItem(Point{4, i}).text;

        if (title.empty() && description.empty() && thumbnailPath.empty() &&
            videoPath.empty() && audioPath.empty()) {
          continue;
        }

        if (title.empty() || description.empty() || thumbnailPath.empty()) {
          std::ignore = System::MessageBoxOK(
              U"タイトル・説明・サムネイル は必須項目です。",
              MessageBoxStyle::Error);
          ok = false;
          break;
        }

        if (not titleSet.emplace(title).second) {
          std::ignore = System::MessageBoxOK(U"タイトルが重複しています。",
                                             MessageBoxStyle::Error);
          ok = false;
          break;
        }

        if (not FileSystem::Exists(thumbnailPath)) {
          std::ignore = System::MessageBoxOK(
              U"サムネイルのファイルが存在しません。", MessageBoxStyle::Error);
          ok = false;
          break;
        }

        {
          if (not Texture{thumbnailPath}) {
            std::ignore =
                System::MessageBoxOK(U"サムネイルを読み込むことができません。",
                                     MessageBoxStyle::Error);
            ok = false;
            break;
          }
        }

        if (videoPath) {
          if (not FileSystem::Exists(videoPath)) {
            std::ignore = System::MessageBoxOK(U"動画ファイルが存在しません。",
                                               MessageBoxStyle::Error);
            ok = false;
            break;
          }
          if (not VideoTexture{videoPath}) {
            std::ignore = System::MessageBoxOK(
                U"動画を読み込むことができません。", MessageBoxStyle::Error);
            ok = false;
            break;
          }
        }
        if (audioPath) {
          if (not FileSystem::Exists(audioPath)) {
            std::ignore = System::MessageBoxOK(U"音声ファイルが存在しません。",
                                               MessageBoxStyle::Error);
            ok = false;
            break;
          }
          if (not Audio{audioPath}) {
            std::ignore = System::MessageBoxOK(
                U"音声を読み込むことができません。", MessageBoxStyle::Error);
            ok = false;
            break;
          }
        }
        uint32 pollCount = 0;
        Array<String> comments = {};

        for (const WorkInfo& workInfo : getData().workInfoList) {
          if (title == workInfo.title) {
            pollCount = workInfo.pollCount;
            comments = workInfo.comments;
          }
        }

        workInfoList << WorkInfo{.title = title,
                                 .description = description,
                                 .thumbnailPath = thumbnailPath,
                                 .videoPath = videoPath,
                                 .audioPath = audioPath,
                                 .pollCount = 0,
                                 .comments = {}};
      }

      if (ok) {
        FileManager& fileManager = getData().fileManager;

        fileManager.backupWorkInfoList(getData().workInfoList);
        getData().workInfoList = workInfoList;
        changeScene(State::Admin, 0);
      }
    }
  }

 private:
  static constexpr int32 TextAlignmentLeft = -1;

  static constexpr int32 TextAlignmentCenter = 0;

  static constexpr int32 TextAlignmentRight = 1;

  static constexpr double CellHeight = 36;

  static constexpr double TitleWidth = 300;

  static constexpr double DescriptionWidth = 900;

  static constexpr double ThumbnailPathWidth = 600;

  static constexpr double VideoPathWidth = 600;

  static constexpr double AudioPathWidth = 600;

  static constexpr Vec2 TableTopLeft = {
      (SceneSize.x - (TitleWidth + DescriptionWidth + ThumbnailPathWidth +
                      VideoPathWidth + AudioPathWidth)) /
          2,
      50};

  static constexpr Vec2 SubmitButtonCenter = {SceneSize.x / 2,
                                              SceneSize.y - 50};

  SimpleTable m_table;

  Optional<Point> m_activeIndex;

  TextEditState m_textEditState;
};
