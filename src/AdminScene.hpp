#pragma once

#include "Util.hpp"

class AdminScene : public App::Scene {
 public:
  AdminScene(const InitData& init) : IScene(init) { updateCameraList(); }

  void update() override {
    Data& data = getData();
    FileManager& fileManager = data.fileManager;
    Array<WorkInfo>& workInfoList = data.workInfoList;
    HashSet<String>& alreadyPolledIDList = data.alreadyPolledIDList;

    if (SimpleGUI::Button(U"投票結果をエクスポート",
                          PollResultExportButtonTopLeft, unspecified, true)) {
      if (Optional<String> filePath = Dialog::SaveFile(
              {FileFilter::CSV()},
              FileSystem::GetFolderPath(SpecialFolder::Documents),
              U"投票結果をエクスポート",
              U"pollResult{}.csv"_fmt(FileManager::GetDateForFileName()))) {
        if (not FileManager::ExportPollResults(*filePath, workInfoList)) {
          System::MessageBoxOK(
              U"ファイル: \"{}\" を保存できませんでした。"_fmt(*filePath),
              MessageBoxStyle::Error);
        }
      }
    }

    if (SimpleGUI::Button(U"作品情報をエクスポート",
                          WorkInfoExportButtonTopLeft, unspecified, true)) {
      if (Optional<String> filePath = Dialog::SaveFile(
              {FileFilter::JSON()},
              FileSystem::GetFolderPath(SpecialFolder::Documents),
              U"作品情報をエクスポート",
              U"workInfoList{}.json"_fmt(FileManager::GetDateForFileName()))) {
        if (not FileManager::SaveWorkInfoList(*filePath, workInfoList)) {
          System::MessageBoxOK(
              U"ファイル: \"{}\" を保存できませんでした。"_fmt(*filePath),
              MessageBoxStyle::Error);
        }
      }
    }

    if (SimpleGUI::Button(U"投票済みIDリストをエクスポート",
                          AlreadyPolledIDListExportButtonTopLeft, unspecified,
                          true)) {
      if (Optional<String> filePath = Dialog::SaveFile(
              {FileFilter::CSV()},
              FileSystem::GetFolderPath(SpecialFolder::Documents),
              U"投票済みIDリストをエクスポート",
              U"alraedyPolledIDList{}.json"_fmt(
                  FileManager::GetDateForFileName()))) {
        if (not FileManager::SaveAlreadyPolledIDList(*filePath,
                                                     alreadyPolledIDList)) {
          System::MessageBoxOK(
              U"ファイル: \"{}\" を保存できませんでした。"_fmt(*filePath),
              MessageBoxStyle::Error);
        }
      }
    }

    if (SimpleGUI::Button(U"作品情報を編集", EditWorkInfoButtonTopLeft,
                          unspecified, true)) {
      changeScene(State::WorkInfoEditor, 0);
    }

    if (SimpleGUI::Button(U"投票結果をリセット", ResetPollResultButtonTopLeft,
                          unspecified, true)) {
      MessageBoxResult result = System::MessageBoxOKCancel(
          U"得票数とコメントをすべて削除します。よろしいですか。",
          MessageBoxStyle::Warning);
      if (result == MessageBoxResult::OK) {
        // 投票結果をバックアップ
        fileManager.backupPollResults(workInfoList);

        workInfoList.each([](WorkInfo& workInfo) {
          workInfo.pollCount = 0;
          workInfo.comments.clear();
        });
      }
    }

    if (SimpleGUI::Button(U"作品情報をリセット", ResetWorksButtonTopLeft,
                          unspecified, true)) {
      MessageBoxResult result = System::MessageBoxOKCancel(
          U"作品情報をすべて削除します。これには、得票数とコメントなども含まれ"
          U"ます。よろしいですか。",
          MessageBoxStyle::Warning);
      if (result == MessageBoxResult::OK) {
        // 作品情報をバックアップ
        fileManager.backupWorkInfoList(workInfoList);

        workInfoList.clear();
      }
    }

    if (SimpleGUI::Button(U"投票済みIDリストをリセット",
                          ResetAlreadyPolledIDListButtonTopLeft, unspecified,
                          true)) {
      MessageBoxResult result = System::MessageBoxOKCancel(
          U"投票済みIDリストをリセットします。よろしいですか。");
      if (result == MessageBoxResult::OK) {
        fileManager.backupAlreadyPolledIDList(alreadyPolledIDList);

        alreadyPolledIDList.clear();
      }
    }

    if (SimpleGUI::Button(U"カメラリストを更新", UpdateCameraListButtonTopLeft,
                          unspecified, true)) {
      updateCameraList();
    }

    SimpleGUI::ListBox(m_cameraListState, CameraListTopLeft, CameraListSize.x,
                       CameraListSize.y, true);

    if (SimpleGUI::ButtonAt(U"メニューへ戻る", BackToMenuSceneButtonCenter,
                            unspecified,
                            not getData().webcamTask.isValid() ||
                                getData().webcamTask.isReady())) {
      fileManager.saveAlreadyPolledIDList(alreadyPolledIDList);
      fileManager.saveWorkInfoList(workInfoList);
      if (m_cameraListState.selectedItemIndex &&
          (not getData().webcam ||
           getData().webcam.cameraIndex() !=
               m_curWebcamInfoList[*m_cameraListState.selectedItemIndex]
                   .cameraIndex)) {
        getData().webcamTask = AsyncTask(
            [idx = m_curWebcamInfoList[*m_cameraListState.selectedItemIndex]
                       .cameraIndex] {
              return Webcam{idx, WebcamResolution, StartImmediately::Yes};
            });
      }
      changeScene(State::Menu, 0);
    }
  }

 private:
  static constexpr Vec2 PollResultExportButtonTopLeft{100.0, 100.0};

  static constexpr Vec2 WorkInfoExportButtonTopLeft{100.0, 150.0};

  static constexpr Vec2 AlreadyPolledIDListExportButtonTopLeft{100.0, 200.0};

  static constexpr Vec2 EditWorkInfoButtonTopLeft{100.0, 300.0};

  static constexpr Vec2 ResetPollResultButtonTopLeft{100.0, 500.0};

  static constexpr Vec2 ResetWorksButtonTopLeft{100.0, 550.0};

  static constexpr Vec2 ResetAlreadyPolledIDListButtonTopLeft{100.0, 600.0};

  static constexpr Vec2 BackToMenuSceneButtonCenter{SceneSize.x / 2,
                                                    SceneSize.y - 50};

  static constexpr Vec2 UpdateCameraListButtonTopLeft{100, 800};

  static constexpr Vec2 CameraListTopLeft{100, 850};

  static constexpr Vec2 CameraListSize{SceneSize.x - 200, 1000};

  void updateCameraList() {
    m_curWebcamInfoList = System::EnumerateWebcams();
    m_cameraListState.items.clear();
    for (const WebcamInfo& info : m_curWebcamInfoList) {
      m_cameraListState.items << info.name;
    }
  }

  Array<WebcamInfo> m_curWebcamInfoList;

  ListBoxState m_cameraListState;
};
