#pragma once

#include <Siv3D.hpp>

struct FightingStick {
  FightingStick() = delete;

  static constexpr int32 CrossButton = 0;
  static constexpr int32 CircleButton = 1;
  static constexpr int32 SquareButton = 2;
  static constexpr int32 TriangleButton = 3;
  static constexpr int32 L1Button = 4;
  static constexpr int32 R1Button = 5;
  static constexpr int32 CreateButton = 6;
  static constexpr int32 OptionButton = 7;
  static constexpr int32 L3Button = 8;
  static constexpr int32 R3Button = 9;
  static constexpr int32 StickUp = 10;
  static constexpr int32 StickRight = 11;
  static constexpr int32 StickDown = 12;
  static constexpr int32 StickLeft = 13;
};
