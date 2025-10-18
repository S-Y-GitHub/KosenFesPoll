#pragma once

#include "WorkInfo.hpp"

class FileManager {
 public:
  FileManager() {
    FilePath appDataPath =
        FileSystem::GetFolderPath(SpecialFolder::LocalAppData);
    if (not appDataPath) {
      throw Error{
          U"アプリケーションのデータを保存するためのパスを取得できませんでした"
          U"。"};
    }

    FilePath appDir = U"{}/KosenFesPoll"_fmt(appDataPath);
    createDirectoryIfNotExists(appDir);

    m_backupDirPath = U"{}/backup"_fmt(appDir);
    createDirectoryIfNotExists(m_backupDirPath);

    m_workInfoListPath = U"{}/workInfoList.json"_fmt(appDir);

    m_alreadyPolledIDListPath = U"{}/alreadyPolledIDList.csv"_fmt(appDir);
  }

  static bool LoadWorkInfoList(const FilePathView path,
                               Array<WorkInfo>& workInfoList) {
    if (const JSON json = JSON::Load(path)) {
      workInfoList = {};
      for (const auto&& [_, value] : json) {
        WorkInfo workInfo;
        if (JSON comments;
            not value.isObject() ||
            not GetElement(value, JSONKeyTitle, workInfo.title) ||
            not GetElement(value, JSONKeyDescription, workInfo.description) ||
            not GetElement(value, JSONKeyThumbnail, workInfo.thumbnailPath) ||
            not GetElement(value, JSONKeyPollCount, workInfo.pollCount) ||
            not GetElement(value, JSONKeyComments, comments) ||
            not FileSystem::Exists(workInfo.thumbnailPath) ||
            not comments.isArray()) {
          return false;
        } else {
          workInfo.comments = {};
          for (const auto&& [_, comment] : comments) {
            if (comment.isString()) {
              workInfo.comments << comment.get<String>();
            } else {
              return false;
            }
          }
        }
        std::ignore = GetElement(value, JSONKeyVideo, workInfo.videoPath);
        std::ignore = GetElement(value, JSONKeyAudio, workInfo.audioPath);
        workInfoList << std::move(workInfo);
      }
      return true;
    }
    return false;
  }

  bool loadWorkInfoList(Array<WorkInfo>& workInfoList) {
    return LoadWorkInfoList(m_workInfoListPath, workInfoList);
  }

  static bool SaveWorkInfoList(const FilePathView path,
                               const Array<WorkInfo>& workInfoList) {
    Array<JSON> workInfoJsonList = {};
    for (const WorkInfo& workInfo : workInfoList) {
      JSON workInfoJson;
      workInfoJson[JSONKeyTitle] = workInfo.title;
      workInfoJson[JSONKeyDescription] = workInfo.description;
      workInfoJson[JSONKeyThumbnail] = workInfo.thumbnailPath;
      if (workInfo.videoPath) {
        workInfoJson[JSONKeyVideo] = workInfo.videoPath;
      }
      if (workInfo.audioPath) {
        workInfoJson[JSONKeyAudio] = workInfo.audioPath;
      }
      workInfoJson[JSONKeyPollCount] = workInfo.pollCount;
      {
        Array<JSON> commentsJSON;
        for (const String& comment : workInfo.comments) {
          commentsJSON << comment;
        }
        workInfoJson[JSONKeyComments] = commentsJSON;
      }

      workInfoJsonList << std::move(workInfoJson);
    }
    return JSON(workInfoJsonList).saveMinimum(path);
  }

  bool saveWorkInfoList(const Array<WorkInfo>& workInfoList) {
    return SaveWorkInfoList(m_workInfoListPath, workInfoList);
  }

  bool backupWorkInfoList(const Array<WorkInfo>& workInfoList) {
    return SaveWorkInfoList(
        U"{}/workInfoList{}.json"_fmt(m_backupDirPath, GetDateForFileName()),
        workInfoList);
  }

  static bool LoadAlreadyPolledIDList(const FilePathView path,
                                      HashSet<String>& alreadyPolledIDList) {
    const CSV csv{path};

    if (not csv) {
      return false;
    }

    for (size_t i = 0; i < csv.rows(); ++i) {
      const Array<String>& row = csv[i];
      if (row.empty()) {
        continue;
      } else if (row.size() == 1) {
        alreadyPolledIDList.emplace(csv[i].front());
      } else {
        return false;
      }
    }

    return true;
  }

  bool loadAlreadyPolledIDList(HashSet<String>& alreadyPolledIDList) {
    return LoadAlreadyPolledIDList(m_alreadyPolledIDListPath,
                                   alreadyPolledIDList);
  }

  static bool SaveAlreadyPolledIDList(
      const FilePathView path, const HashSet<String>& alreadyPolledIDList) {
    CSV csv;
    for (const String& alreadyPolledID : alreadyPolledIDList) {
      csv.writeRow(alreadyPolledID);
    }
    return csv.save(path);
  }

  bool saveAlreadyPolledIDList(const HashSet<String>& alreadyPolledIDList) {
    return SaveAlreadyPolledIDList(m_alreadyPolledIDListPath,
                                   alreadyPolledIDList);
  }

  bool backupAlreadyPolledIDList(const HashSet<String>& alreadyPolledIDList) {
    return SaveAlreadyPolledIDList(U"{}/alreadyPolledIDList{}.csv"_fmt(
                                       m_backupDirPath, GetDateForFileName()),
                                   alreadyPolledIDList);
  }

  static bool ExportPollResults(const FilePathView path,
                                const Array<WorkInfo>& workInfoList) {
    CSV csv;
    for (const WorkInfo& workInfo : workInfoList) {
      csv.write(workInfo.title);
      csv.write(workInfo.pollCount);
      for (const String& comment : workInfo.comments) {
        csv.write(comment);
      }
      csv.newLine();
    }
    return csv.save(path);
  }

  bool backupPollResults(const Array<WorkInfo>& workInfoList) {
    return ExportPollResults(
        U"{}/pollResults{}.csv"_fmt(m_backupDirPath, GetDateForFileName()),
        workInfoList);
  }

  static String GetDateForFileName() {
    const DateTime now = DateTime::Now();
    return U"{}{:0>2}{:0>2}_{:0>2}{:0>2}{:0>2}"_fmt(
        now.year, now.month, now.day, now.hour, now.minute, now.second);
  }

 private:
  static constexpr StringView JSONKeyTitle = U"title";

  static constexpr StringView JSONKeyDescription = U"description";

  static constexpr StringView JSONKeyThumbnail = U"thumbnail";

  static constexpr StringView JSONKeyPollCount = U"pollCount";

  static constexpr StringView JSONKeyComments = U"comments";

  static constexpr StringView JSONKeyVideo = U"video";

  static constexpr StringView JSONKeyAudio = U"audio";

  FilePath m_backupDirPath;

  FilePath m_workInfoListPath;

  FilePath m_alreadyPolledIDListPath;

  void createDirectoryIfNotExists(const FilePathView path) {
    if (not FileSystem::Exists(path) &&
        not FileSystem::CreateDirectories(path)) {
      throw Error{U"ディレクトリ: \"{}\" を作成できませんでした。"_fmt(path)};
    }
  }

  template <typename T>
  static bool GetElement(const JSON& obj, const StringView key, T& value) {
    if (obj.hasElement(key)) {
      if constexpr (std::is_same_v<T, JSON>) {
        value = obj[key];
        return true;
      } else if (Optional<T> optV = obj[key].getOpt<T>()) {
        value = *optV;
        return true;
      }
    }
    return false;
  }
};
