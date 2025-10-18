#pragma once

#include "Util.hpp"

class EnterScene : public App::Scene {
 public:
  EnterScene(const InitData& init)
      : IScene(init),
        m_backToPollSceneButtonText(
            FontAsset{BackToPollSceneButtonFont}(BackToPollSceneButtonText)),
        m_titleText(FontAsset{TitleFont}(getData().curPollTitle)),
        m_submitButtonText(FontAsset{SubmitButtonFont}(SubmitButtonText)) {
    m_backToPollSceneButtonRegion =
        m_backToPollSceneButtonText.region(BackToPollSceneButtonTopLeft);
    {
      // 試し書き用テクスチャ
      RenderTexture tempTexture{SceneSize};
      const ScopedRenderTarget2D target{tempTexture};

      double minFontSize = 1.0;
      double maxFontSize = TitleMaxFontSize;

      do {
        m_titleFontSize = (minFontSize + maxFontSize) * 0.5;
        if (m_titleText.draw(m_titleFontSize, TitleRegion, TitleTextColor)) {
          minFontSize = m_titleFontSize;
        } else {
          maxFontSize = m_titleFontSize;
        }

      } while (1.0 <= maxFontSize - minFontSize);

      m_titleFontSize *= 0.9;  // XXX なぜか表示できないことがある。
    }
  }

  void update() override {
    m_backToPollSceneButtonRegion.draw(BackToPollSceneButtonColor);
    m_backToPollSceneButtonText.draw(BackToPollSceneButtonTopLeft,
                                     BackToPollSceneButtonTextColor);
    if (m_backToPollSceneButtonRegion.leftClicked() ||
        Down(getData().gamepad, FightingStick::CircleButton)) {
      getData().curPollTitle.clear();
      changeScene(State::Poll, 0);
      return;
    }

    if (SubmitButtonRegion.leftClicked() ||
        Down(getData().gamepad, FightingStick::CrossButton)) {
      MouseL.clearInput();
      Data& data = getData();
      data.alreadyPolledIDList.emplace(data.curPollID);
      Array<WorkInfo>& workInfoList = data.workInfoList;
      for (WorkInfo& workInfo : workInfoList) {
        if (workInfo.title == data.curPollTitle) {
          ++workInfo.pollCount;
          workInfo.comments << m_commentTextState.text;
          changeScene(State::Menu, 0);
          return;
        }
      }
      throw Error{U"投票先の作品が見つかりません。 作品名: \"{}\""_fmt(
          data.curPollTitle)};
    }

    TitleRegion.draw(TitleBackgroundColor);
    m_titleText.draw(m_titleFontSize, TitleRegion, TitleTextColor);

    {
      const Transformer2D transformer2{
          Mat3x2::Identity(),
          Mat3x2::Translate(
              CommentTextAreaTopLeft)};  // XXX なんかマウスがずれるので対策
      const Transformer2D transformer{Mat3x2::Scale(CommentTextAreaScale)
                                          .translated(CommentTextAreaTopLeft)};
      SimpleGUI::TextArea(m_commentTextState, Vec2::Zero(),
                          CommentTextAreaScaledSize);
    }

    SubmitButtonRegion.draw(SubmitButtonColor);
    m_submitButtonText.drawAt(SubmitButtonCenter, SubmitButtonTextColor);
  }

 private:
  static constexpr ColorF BackToPollSceneButtonColor = Palette::Yellow;

  static constexpr ColorF BackToPollSceneButtonTextColor = Palette::Black;

  static constexpr Vec2 BackToPollSceneButtonTopLeft{50, 50};

  static constexpr Vec2 BackToPollSceneButtonSize{1200, 300};

  static constexpr AssetNameView BackToPollSceneButtonFont = U"Font100";

  static constexpr StringView BackToPollSceneButtonText = U"←戻る";

  static constexpr Vec2 TitleTextLeftCenter{400, 600};

  static constexpr Vec2 TitleSize{3040, 400};

  static constexpr double TitleMaxFontSize = 300;

  static constexpr RectF TitleRegion{Arg::leftCenter(TitleTextLeftCenter),
                                     TitleSize};

  static constexpr AssetNameView TitleFont = U"Font300";

  static constexpr ColorF TitleBackgroundColor = Palette::Floralwhite;

  static constexpr ColorF TitleTextColor = Palette::Darkorange;

  static constexpr Vec2 EnterCommentTextCenterLeft{400, 950};

  static constexpr Vec2 CommentTextAreaTopLeft{400, 800};

  static constexpr Vec2 CommentTextAreaSize{3040, 960};

  static constexpr double CommentTextAreaScale = 2.5;

  static constexpr Vec2 CommentTextAreaScaledSize =
      CommentTextAreaSize / CommentTextAreaScale;

  static constexpr Vec2 SubmitButtonCenter{SceneSize.x / 2, SceneSize.y - 200};

  static constexpr Vec2 SubmitButtonSize{2000, 350};

  static constexpr RectF SubmitButtonRegion{Arg::center(SubmitButtonCenter),
                                            SubmitButtonSize};

  static constexpr ColorF SubmitButtonColor = Palette::Orange;

  static constexpr ColorF SubmitButtonTextColor = Palette::Black;

  static constexpr AssetNameView SubmitButtonFont = U"Font200";

  static constexpr StringView SubmitButtonText = U"投票を確定";

  DrawableText m_backToPollSceneButtonText;

  RectF m_backToPollSceneButtonRegion;

  DrawableText m_titleText;

  double m_titleFontSize;

  DrawableText m_submitButtonText;

  TextAreaEditState m_commentTextState;
};