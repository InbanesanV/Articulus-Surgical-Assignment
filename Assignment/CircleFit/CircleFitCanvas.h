#pragma once

#include "../Assignment/Canvas.h"
#include "../Shared/Grid.h"

#include <optional>

class CircleFitCanvas final : public Canvas
{
public:
    void display() override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

private:
    GridMask selected_;
    std::optional<Circle> fit_;
};
