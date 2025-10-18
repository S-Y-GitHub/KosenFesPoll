#pragma once

#include "Util.hpp"

class MenuScene : public App::Scene {
 public:
  MenuScene(const InitData& init)
      : IScene(init),

        m_textPoll(FontAsset{TextPollFont}(U"投票")),
        m_textScanQRCode(
            FontAsset{TextScanQRCodeFont}(U"QRコードをスキャンしてください。")),
        m_textEnterPassword(FontAsset{TextEnterPasswordFont}(
            U"パスワードを入力してください。")),

        m_stopwatchAuthAdmin(),

        m_authAdmin(false) {
    Scene::SetBackground(Palette::White);
  }

  void update() override {
    if (KeyEscape.down()) {
      m_authAdmin = not m_authAdmin;

      if (m_authAdmin) {
        m_stopwatchAuthAdmin.restart();
      } else {
        m_stopwatchAuthAdmin.reset();
      }
    } else if (AuthTimelimitSeconds < m_stopwatchAuthAdmin.elapsed()) {
      m_authAdmin = false;
      m_stopwatchAuthAdmin.reset();
    }

    if (m_authAdmin) {
      TextInput::UpdateText(m_curPassword);

      if (KeyEnter.down()) {
        if (m_curPassword.trimmed() == Password) {
          changeScene(State::Admin, 0);
        } else {
          m_curPassword.clear();
        }
      }
    } else {
      if (AsyncTask<Webcam>& webcamTask = getData().webcamTask;
          webcamTask.isReady()) {
        getData().webcam = webcamTask.get();
      }

      if (Webcam& webcam = getData().webcam) {
        if (webcam.hasNewFrame()) {
          webcam.getFrame(m_imageBuffer);

          m_cameraTexture.fill(m_imageBuffer);

          m_qrPos.reset();
          if (QRContent content = getData().qrScanner.scanOne(m_imageBuffer)) {
            m_qrPos = content.quad;

            if (content.text == Password) {
              changeScene(State::Admin, 0);
              return;
            } else if (content.text.starts_with(PollPassPrefix)) {
              const StringView pass =
                  content.text.substrView(PollPassPrefix.size());

              if (not getData().alreadyPolledIDList.contains(pass)) {
                getData().curPollID = pass;
                changeScene(State::Poll, 0);
              }
            }
          }
        }
      }
    }
  }

  void draw() const override {
    m_textPoll.draw(Arg::topCenter(TextPollTopCenter), TextPollColor);
    m_textScanQRCode.drawAt(TextScanQRCodeCenter, TextScanQRCodeColor);

    if (m_cameraTexture) {
      double scale = (WebcamSize / m_cameraTexture.size()).minComponent();
      {
        const Transformer2D transformer{
            Mat3x2::Scale(scale).translated(WebcamTextureTopLeft)};
        m_cameraTexture.draw(Vec2::Zero());

        if (m_qrPos) {
          m_qrPos->drawFrame(4.0, Palette::Red);
        }
      }
    }

    if (m_authAdmin) {
      Rect{AuthAdminTopLeft, AuthAdminSize}.draw(AuthAdminBackgroundColor);

      m_textEnterPassword.draw(Arg::topCenter(TextEnterPasswordTopCenter),
                               TextEnterPasswordColor);

      DrawableText textPassword =
          FontAsset{TextPasswordFont}(String(m_curPassword.size(), U'*'));

      RectF textPasswordRegion = textPassword.regionAt(TextPasswordCenter);
      textPasswordRegion.draw(TextPasswordBackgroundColor);

      textPassword.drawAt(TextPasswordCenter, TextPasswordColor);
    }
  }

 private:
  /// @brief 管理者モード認証画面 サイズ
  static constexpr Size AuthAdminSize{2560, 1440};

  /// @brief 管理者モード認証画面 位置（左上）
  static constexpr Point AuthAdminTopLeft = (SceneSize - AuthAdminSize) / 2;

  /// @brief 管理者モード認証画面 背景色
  static constexpr ColorF AuthAdminBackgroundColor = Palette::Gray;

  /// @brief 管理者モード認証画面 時間制限（秒）
  static constexpr SecondsF AuthTimelimitSeconds{10.0};

  /// @brief テキスト: "パスワードを入力してください。" 位置（左上）
  static constexpr Point TextEnterPasswordTopLeft =
      AuthAdminTopLeft + Point{50, 50};

  /// @brief テキスト: "投票" フォント名
  static constexpr AssetNameView TextPollFont = U"Font300";

  /// @brief テキスト: "投票" 文字色
  static constexpr ColorF TextPollColor = Palette::Orange;

  /// @brief テキスト: "投票" 位置（中央上）
  static constexpr Point TextPollTopCenter{SceneSize.x / 2, 50};

  /// @brief テキスト: "QRコードをスキャンしてください。" フォント名
  static constexpr AssetNameView TextScanQRCodeFont = U"Font200";

  /// @brief テキスト: "QRコードをスキャンしてください。" 文字色
  static constexpr ColorF TextScanQRCodeColor = Palette::Black;

  /// @brief テキスト: "QRコードをスキャンしてください。" 位置（中央）
  static constexpr Point TextScanQRCodeCenter{SceneSize.x / 2, 600};

  static constexpr Point WebcamTextureTopLeft{
      (SceneSize.x - WebcamResolution.x) / 2,
      (SceneSize.y - WebcamResolution.y) - 50};

  static constexpr Vec2 WebcamSize{1920, 1080};

  static constexpr RectF WebcamRegion{WebcamTextureTopLeft, WebcamSize};

  /// @brief テキスト: "パスワードを入力してください。" フォント名
  static constexpr AssetNameView TextEnterPasswordFont = U"Font100";

  /// @brief テキスト: "パスワードを入力してください。" 文字色
  static constexpr ColorF TextEnterPasswordColor = Palette::Black;

  /// @brief テキスト: "パスワードを入力してください。" 位置（中央）
  static constexpr Point TextEnterPasswordTopCenter{SceneSize.x / 2,
                                                    AuthAdminTopLeft.y + 50};

  /// @brief テキスト: （パスワードの文字数を'*'で表示） フォント名
  static constexpr AssetNameView TextPasswordFont = U"Font100";

  /// @brief テキスト: "パスワードを入力してください。" 文字色
  static constexpr ColorF TextPasswordColor = Palette::White;

  /// @brief テキスト: "パスワードを入力してください。" 背景色
  static constexpr ColorF TextPasswordBackgroundColor = Palette::Black;

  /// @brief テキスト: （パスワードの文字数を'*'で表示） 位置（中央）
  static constexpr Point TextPasswordCenter = SceneSize / 2;

  /// @brief "投票"
  DrawableText m_textPoll;

  /// @brief "QRコードをスキャンしてください。"
  DrawableText m_textScanQRCode;

  /// @brief "パスワードを入力してください。"
  DrawableText m_textEnterPassword;

  /// @brief Webカメラ テクスチャ
  DynamicTexture m_cameraTexture;

  /// @brief 管理者モード認証画面 時間制限用 ストップウォッチ
  Stopwatch m_stopwatchAuthAdmin;

  /// @brief Webカメラ 接続確認 ストップウォッチ
  Stopwatch m_stopwatchScanWebcamConnection;

  Optional<Quad> m_qrPos;

  /// @brief 入力中のパスワード
  String m_curPassword;

  /// @brief 画像バッファ
  Image m_imageBuffer;

  /// @brief 管理者モード認証画面 表示フラグ
  bool m_authAdmin;
};
