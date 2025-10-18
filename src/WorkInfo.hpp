#pragma once

#include <Siv3D.hpp>

struct WorkInfo {
  /// @brief タイトル
  String title;

  /// @brief 説明
  String description;

  /// @brief サムネイルのパス
  FilePath thumbnailPath;

  /// @brief 動画のパス（存在しない場合は空文字）
  FilePath videoPath;

  /// @brief 音声のパス（存在しない場合は空文字）
  FilePath audioPath;

  /// @brief 投票数
  uint32 pollCount;

  /// @brief コメントリスト
  Array<String> comments;
};
