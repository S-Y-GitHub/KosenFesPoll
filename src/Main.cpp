#include "AdminScene.hpp"
#include "EnterScene.hpp"
#include "MenuScene.hpp"
#include "PollScene.hpp"
#include "WorkInfoEditorScene.hpp"

void Main() {
  System::SetTerminationTriggers(UserAction::CloseButtonClicked);

  Scene::SetResizeMode(ResizeMode::Keep);
  Scene::Resize(SceneSize);

  Scene::SetBackground(Palette::White);

  Window::Resize(WindowSize);
  Window::SetStyle(WindowStyle::Sizable);

  //
  const Array<std::pair<String, int32>> Fonts = {{U"Font100", 100},
                                                 {U"Font200", 200},
                                                 {U"Font300", 300},
                                                 {U"Font400", 400},
                                                 {U"Font500", 500}};
  // フォント読み込み
  for (const auto& [fontName, fontSize] : Fonts) {
    FontAsset::Register(fontName, fontSize);
  }

  App manager{};
  manager.add<MenuScene>(State::Menu);
  manager.add<PollScene>(State::Poll);
  manager.add<AdminScene>(State::Admin);
  manager.add<WorkInfoEditorScene>(State::WorkInfoEditor);
  manager.add<EnterScene>(State::Enter);

  manager.init(State::Menu, 0);

  std::shared_ptr<Data> data = manager.get();

  data->webcamTask = AsyncTask(
      [] { return Webcam{0, WebcamResolution, StartImmediately::Yes}; });
  data->gamepad = Gamepad(0);

  data->fileManager.loadAlreadyPolledIDList(data->alreadyPolledIDList);
  data->fileManager.loadWorkInfoList(data->workInfoList);

  Stopwatch stopwatch;
  stopwatch.start();

  constexpr Duration backupTime = 60s;
  while (System::Update()) {
    manager.update();
    if (backupTime < stopwatch.elapsed()) {
      stopwatch.restart();
      data->fileManager.backupPollResults(data->workInfoList);
      data->fileManager.backupWorkInfoList(data->workInfoList);
    }
  }

  data->fileManager.saveWorkInfoList(data->workInfoList);
  data->fileManager.saveAlreadyPolledIDList(data->alreadyPolledIDList);
}
