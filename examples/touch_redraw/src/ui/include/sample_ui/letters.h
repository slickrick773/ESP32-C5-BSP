// SPDX-License-Identifier: MIT
// Small block letters, 5 dots wide and 7 tall. Capitals, digits and punctuation;
// a lower-case letter is drawn as its capital.
#pragma once
#include <cstdint>

namespace sample_ui {
constexpr int LetterWidth = 5;
constexpr int LetterHeight = 7;

// One line of dots, line 0 at the top. Bit 4 is the left-most dot. A character
// with no drawing, or a line outside the letter, has no dots.
uint8_t letterDots(char letter, int line);
}
