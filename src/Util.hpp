#pragma once

#include "FightingStick.hpp"
#include "FileManager.hpp"

static constexpr Size SceneSize{3840, 2160};

static constexpr Size WindowSize = SceneSize / 3;

static constexpr StringView PollPassPrefix = U"KosenFesPoll";

static constexpr StringView Password = U"admin";

static constexpr Size WebcamResolution{1920, 1080};

struct Data {
  AsyncTask<Webcam> webcamTask;

  Webcam webcam;

  QRScanner qrScanner;

  HashSet<String> alreadyPolledIDList;

  String curPollTitle;

  String curPollID;

  Array<WorkInfo> workInfoList;

  FileManager fileManager;

  Optional<detail::Gamepad_impl> gamepad;
};

static inline bool Down(const Optional<detail::Gamepad_impl>& gamepad,
                        const int32 idx) {
  if (not gamepad || not *gamepad || gamepad->buttons.size() <= idx) {
    return false;
  }
  return gamepad->buttons[idx].down();
}

enum class State : uint8 {
  /// @brief メニュー画面
  Menu,

  /// @brief 投票画面
  Poll,

  /// @brief 管理者画面
  Admin,

  /// @brief 作品情報エディタ画面
  WorkInfoEditor,

  /// @brief コメント入力画面
  Enter
};

using App = SceneManager<State, Data>;
