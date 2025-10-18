#pragma once

#include "Util.hpp"

class WorkPanel {
 public:
  static constexpr ColorF WorkPanelBackgroundColor = Palette::Lightgray;

  static constexpr Size WorkPanelSize{3000, 2000};

  static constexpr Vec2 TitleSize{2500, 250};

  static constexpr AssetNameView TitleFont = U"Font200";

  static constexpr double TitleFontMaxSize = 200;

  static constexpr Vec2 TitleCenter = {WorkPanelSize.x / 2, 150};

  static constexpr RectF TitleRegion{Arg::center(TitleCenter), TitleSize};

  static constexpr ColorF TitleColor = Palette::Black;

  static constexpr ColorF TitleBackgroundColor = Palette::Wheat;

  static constexpr Size ThumbnailSize{2560, 1440};

  static constexpr Point ThumbnailCenter = {WorkPanelSize.x / 2,
                                            300 + ThumbnailSize.y / 2};

  static constexpr AssetNameView DescriptionFont = U"Font100";

  static constexpr double DescriptionFontMaxSize = 100;

  static constexpr ColorF DesciptionColor = Palette::Black;

  static constexpr ColorF DescriptionBackgroundColor = Palette::White;

  static constexpr Size DescriptionSize{WorkPanelSize.x - 100, 200};

  static constexpr Point DescriptionTopLeft{
      (WorkPanelSize.x - DescriptionSize.x) / 2, 1750};

  static constexpr RectF DescriptionRegion{DescriptionTopLeft, DescriptionSize};

  void updateVideoIfExists() {
    if (m_video) {
      const ScopedRenderTarget2D target{
          m_texture.clear(WorkPanelBackgroundColor)};

      TitleRegion.draw(TitleBackgroundColor);
      m_title.drawAt(m_titleFontSize, TitleCenter, TitleColor);

      m_video.advance();
      m_video.scaled(m_videoScale).drawAt(ThumbnailCenter);

      DescriptionRegion.draw(DescriptionBackgroundColor);
      m_description.draw(m_descriptionFontSize, DescriptionRegion,
                         DesciptionColor);
    }
  }

  void updateThumbnail() {
    const ScopedRenderTarget2D target{
        m_texture.clear(WorkPanelBackgroundColor)};

    TitleRegion.draw(TitleBackgroundColor);
    m_title.drawAt(m_titleFontSize, TitleCenter, TitleColor);

    m_thumbnail.scaled(m_thumbnailScale).drawAt(ThumbnailCenter);

    DescriptionRegion.draw(DescriptionBackgroundColor);
    m_description.draw(m_descriptionFontSize, DescriptionRegion,
                       DesciptionColor);
  }

  const Texture& getTexture() const noexcept { return m_texture; }

  WorkPanel(const WorkInfo& info)
      : m_texture(WorkPanelSize),
        m_title(FontAsset{TitleFont}(info.title)),
        m_description(FontAsset{DescriptionFont}(info.description)),
        m_thumbnail(info.thumbnailPath),
        m_thumbnailScale((ThumbnailSize / m_thumbnail.size()).minComponent()),
        m_isActive(false),
        m_videoScale(-1.0) {
    {
      // 試し書き用テクスチャ
      const ScopedRenderTarget2D target{
          m_texture.clear(WorkPanelBackgroundColor)};

      // タイトルと説明文のフォントサイズを二分探索で求める。

      double minFontSize;
      double maxFontSize;

      {
        minFontSize = 1.0;
        maxFontSize = TitleFontMaxSize;

        do {
          m_titleFontSize = (minFontSize + maxFontSize) * 0.5;
          if (m_title.draw(m_titleFontSize, TitleRegion)) {
            minFontSize = m_titleFontSize;
          } else {
            maxFontSize = m_titleFontSize;
          }
        } while (1.0 <= maxFontSize - minFontSize);
      }

      {
        minFontSize = 1.0;
        maxFontSize = DescriptionFontMaxSize;

        do {
          m_descriptionFontSize = (minFontSize + maxFontSize) * 0.5;
          if (m_description.draw(m_descriptionFontSize, DescriptionRegion)) {
            minFontSize = m_titleFontSize;
          } else {
            maxFontSize = m_titleFontSize;
          }
        } while (1.0 <= maxFontSize - minFontSize);
      }
    }

    if (info.audioPath) {
      m_audio = Audio{Audio::Stream, info.audioPath, Loop::Yes};
    }
    if (info.videoPath) {
      m_video = VideoTexture{info.videoPath, Loop::Yes};
      m_videoScale = (ThumbnailSize / m_video.size()).minComponent();
    }

    updateThumbnail();
  }

  void setActive(const bool isActive) {
    m_isActive = isActive;
    if (isActive) {
      if (m_audio) {
        m_audio.play();
      }
    } else {
      if (m_video) {
        m_video.setPosSec(0);
        updateThumbnail();
      }
      if (m_audio) {
        m_audio.stop();
        m_audio.seekTime(0);
      }
    }
  }

 private:
  RenderTexture m_texture;

  double m_titleFontSize;

  DrawableText m_title;

  double m_descriptionFontSize;

  DrawableText m_description;

  Texture m_thumbnail;

  double m_thumbnailScale;

  Audio m_audio;

  VideoTexture m_video;

  double m_videoScale;

  bool m_isActive;
};

class PollScene : public App::Scene {
 public:
  PollScene(const InitData& init)
      : IScene(init),
        m_backToMenuSceneButtonText(
            FontAsset{BackToMenuSceneButtonFont}(BackToMenuSceneButtonText)),
        m_curIdx(0),
        m_transitionTime(-1.0),
        m_transitionLeft(false) {
    // 戻るボタンが描画される領域を計算
    m_backToMenuSceneButtonRegion =
        m_backToMenuSceneButtonText.region(BackToMenuSceneButtonTopLeft);

    for (const WorkInfo& workInfo : getData().workInfoList) {
      m_workPanels << WorkPanel{workInfo};
    }
  }

  void update() override {
    if (m_workPanels.empty()) {
      return;
    }

    if (m_backToMenuSceneButtonRegion.leftClicked() ||
        Down(getData().gamepad, FightingStick::CircleButton)) {
      getData().curPollID.clear();
      changeScene(State::Menu, 0);
      return;
    }

    if (KeyLeft.down() || Down(getData().gamepad, FightingStick::StickLeft)) {
      m_workPanels[m_curIdx].setActive(false);
      m_curIdx = rightIdx(m_curIdx);
      m_transitionTime = 0.0;
      m_transitionLeft = true;
    } else if (KeyRight.down() ||
               Down(getData().gamepad, FightingStick::StickRight)) {
      m_workPanels[m_curIdx].setActive(false);
      m_curIdx = leftIdx(m_curIdx);
      m_transitionTime = 0.0;
      m_transitionLeft = false;
    } else if (0 <= m_transitionTime) {
      m_transitionTime += Scene::DeltaTime();

      if (TransitionTimeSeconds <= m_transitionTime) {
        m_workPanels[m_curIdx].setActive(true);
        m_transitionTime = -1.0;
      }
    } else {
      // 動画があれば更新
      m_workPanels[m_curIdx].updateVideoIfExists();
    }

    if (KeySpace.down() || KeyEnter.down() ||
        Down(getData().gamepad, FightingStick::CrossButton)) {
      getData().curPollTitle = getData().workInfoList[m_curIdx].title;
      changeScene(State::Enter, 0);
    }
  }

  void draw() const override {
    if (m_workPanels.empty()) {
      return;
    }

    if (m_transitionTime < 0.0) {
      m_workPanels[leftIdx(m_curIdx)]
          .getTexture()
          .scaled(SidePanelScale)
          .drawAt(LeftPanelCenter);
      m_workPanels[rightIdx(m_curIdx)]
          .getTexture()
          .scaled(SidePanelScale)
          .drawAt(RightPanelCenter);
      m_workPanels[m_curIdx].getTexture().drawAt(MainPanelCenter);
    } else {
      const double e = EaseOutExpo(m_transitionTime / TransitionTimeSeconds);

      const double scaleIn = Math::Lerp(SidePanelScale, 1.0, e);
      const double scaleOut = Math::Lerp(1.0, SidePanelScale, e);

      if (m_transitionLeft) {
        // 中央から左
        m_workPanels[leftIdx(m_curIdx)].getTexture().scaled(scaleOut).drawAt(
            MainPanelCenter.lerp(LeftPanelCenter, e));
        // 右
        if (0.5 < e) {
          m_workPanels[rightIdx(m_curIdx)]
              .getTexture()
              .scaled(SidePanelScale)
              .drawAt(RightPanelCenter);
        }
        // 右から中央
        m_workPanels[m_curIdx].getTexture().scaled(scaleIn).drawAt(
            RightPanelCenter.lerp(MainPanelCenter, e));
      } else {
        // 中央から右
        m_workPanels[rightIdx(m_curIdx)].getTexture().scaled(scaleOut).drawAt(
            MainPanelCenter.lerp(RightPanelCenter, e));
        // 左
        if (0.5 < e) {
          m_workPanels[leftIdx(m_curIdx)]
              .getTexture()
              .scaled(SidePanelScale)
              .drawAt(LeftPanelCenter);
        }
        // 左から中央
        m_workPanels[m_curIdx].getTexture().scaled(scaleIn).drawAt(
            LeftPanelCenter.lerp(MainPanelCenter, e));
      }
    }

    m_backToMenuSceneButtonRegion.draw(BackToMenuSceneButtonColor);
    m_backToMenuSceneButtonText.draw(BackToMenuSceneButtonTopLeft,
                                     BackToMenuSceneButtonTextColor);
  }

 private:
  static constexpr ColorF BackToMenuSceneButtonColor = Palette::Yellow;

  static constexpr ColorF BackToMenuSceneButtonTextColor = Palette::Black;

  static constexpr Vec2 BackToMenuSceneButtonTopLeft{50, 50};

  static constexpr AssetNameView BackToMenuSceneButtonFont = U"Font100";

  static constexpr StringView BackToMenuSceneButtonText = U"←戻る";

  static constexpr double TransitionTimeSeconds = 1.0;

  static constexpr Size MainPanelSize{1920, 1080};

  static constexpr Point MainPanelCenter = SceneSize / 2;

  static constexpr double SidePanelScale = 0.5;

  static constexpr int32 PanelPadding = 50;

  static constexpr Point LeftPanelCenter{
      MainPanelCenter.x - MainPanelSize.x / 2 - PanelPadding -
          static_cast<int32>(MainPanelSize.x * SidePanelScale) / 2,
      SceneSize.y / 2};

  static constexpr Point RightPanelCenter{
      MainPanelCenter.x + MainPanelSize.x / 2 + PanelPadding +
          static_cast<int32>(MainPanelSize.x * SidePanelScale) / 2,
      SceneSize.y / 2};

  DrawableText m_backToMenuSceneButtonText;

  RectF m_backToMenuSceneButtonRegion;

  Array<WorkPanel> m_workPanels;

  int32 m_curIdx;

  double m_transitionTime;

  /// <summary>
  /// 移動の方向 true: 左, false: 右
  /// </summary>
  bool m_transitionLeft;

  int32 rightIdx(int32 idx) const noexcept {
    ++idx;
    if (static_cast<int32>(m_workPanels.size()) <= idx) {
      idx = 0;
    }
    return idx;
  }

  int32 leftIdx(int32 idx) const noexcept {
    --idx;
    if (idx < 0) {
      idx = static_cast<int32>(m_workPanels.size()) - 1;
    }
    return idx;
  }
};
