#pragma once

#include <borealis/core/view.hpp>

/// The little TV with antennas of the app: it looks for a signal while something loads, sleeps where there is
/// nothing to show, gets dizzy when the signal is lost and smiles on the first start.
/// XML attribute "mood": searching (default), sleeping, dizzy, happy
class MascotView : public brls::View {
public:
    enum class Mood { SEARCHING, SLEEPING, DIZZY, HAPPY };

    MascotView();

    void setMood(Mood value) { this->mood = value; }
    Mood getMood() const { return this->mood; }

    /// Draws it anywhere: width / height is 1.2, the center of the box is given
    static void paint(NVGcontext* vg, float centerX, float centerY, float width, Mood mood, float alpha);

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

    static brls::View* create();

private:
    Mood mood = Mood::SEARCHING;
};
