#include "view/mascot.hpp"

#include <algorithm>
#include <cmath>

#include <borealis/core/time.hpp>

MascotView::MascotView() {
    this->setFocusable(false);
    this->registerStringXMLAttribute("mood", [this](const std::string& value) {
        this->mood = value == "sleeping" ? Mood::SLEEPING
                     : value == "dizzy"  ? Mood::DIZZY
                     : value == "happy"  ? Mood::HAPPY
                                         : Mood::SEARCHING;
    });
}

void MascotView::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
                      brls::FrameContext* ctx) {
    MascotView::paint(vg, x + width / 2, y + height / 2, std::min(width, height * 1.2f), mood, this->getAlpha());
}

// Drawn on a sheet of 120 x 100
void MascotView::paint(NVGcontext* vg, float centerX, float centerY, float width, Mood mood, float alpha) {
    auto seconds      = static_cast<float>(std::fmod(brls::getCPUTimeUsec() / 1000000.0, 3600.0));
    auto shade        = [alpha](NVGcolor color, float strength = 1) { return nvgTransRGBAf(color, alpha * strength); };
    NVGcolor body     = mood == Mood::SLEEPING ? nvgRGB(150, 86, 0) : nvgRGB(255, 145, 0);
    NVGcolor light    = mood == Mood::SLEEPING ? nvgRGB(178, 142, 0) : nvgRGB(255, 204, 0);
    NVGcolor screen   = nvgRGB(18, 18, 18);
    auto line         = [vg](float x1, float y1, float x2, float y2) {
        nvgMoveTo(vg, x1, y1);
        nvgLineTo(vg, x2, y2);
    };

    nvgSave(vg);
    nvgTranslate(vg, centerX, centerY);
    nvgScale(vg, width / 120, width / 120);
    if (mood == Mood::DIZZY) nvgRotate(vg, 0.06f * std::sin(seconds * 4));
    if (mood == Mood::SLEEPING) nvgTranslate(vg, 0, 1.2f * std::sin(seconds * 1.6f));
    nvgTranslate(vg, -60, -50);
    nvgLineCap(vg, NVG_ROUND);
    nvgLineJoin(vg, NVG_ROUND);

    // Antennas: they turn towards the signal, hang while it sleeps, and one is bent without a signal
    float sway  = mood == Mood::SEARCHING ? 7 * std::sin(seconds * 2.4f) : mood == Mood::HAPPY ? 2 * std::sin(seconds * 3) : 0;
    float tipY  = mood == Mood::SLEEPING ? 22 : 11;
    float leftX = mood == Mood::SLEEPING ? 34 : 42 + sway, rightX = mood == Mood::SLEEPING ? 86 : 78 + sway;
    nvgBeginPath(vg);
    if (mood == Mood::DIZZY) {
        nvgMoveTo(vg, 60, 32);
        nvgLineTo(vg, 44, 18);
        nvgLineTo(vg, 32, 24);
        leftX = 32;
    } else {
        line(60, 32, leftX, tipY);
    }
    line(60, 32, rightX, tipY);
    nvgStrokeWidth(vg, 5);
    nvgStrokeColor(vg, shade(body));
    nvgStroke(vg);
    nvgBeginPath(vg);
    nvgCircle(vg, leftX, mood == Mood::DIZZY ? 24 : tipY, 5);
    nvgCircle(vg, rightX, tipY, 5);
    nvgFillColor(vg, shade(light));
    nvgFill(vg);

    // Signal waves leave the tips one after the other
    if (mood == Mood::SEARCHING) {
        for (int wave = 0; wave < 2; wave++) {
            float progress = std::fmod(seconds * 0.9f + wave * 0.5f, 1.0f);
            nvgBeginPath(vg);
            nvgArc(vg, leftX, tipY, 8 + 10 * progress, NVG_PI * 0.95f, NVG_PI * 1.35f, NVG_CW);
            nvgMoveTo(vg, rightX + (8 + 10 * progress) * std::cos(NVG_PI * 1.65f),
                      tipY + (8 + 10 * progress) * std::sin(NVG_PI * 1.65f));
            nvgArc(vg, rightX, tipY, 8 + 10 * progress, NVG_PI * 1.65f, NVG_PI * 2.05f, NVG_CW);
            nvgStrokeWidth(vg, 2.5f);
            nvgStrokeColor(vg, shade(light, 1 - progress));
            nvgStroke(vg);
        }
    }

    nvgBeginPath(vg);
    nvgRoundedRect(vg, 20, 31, 80, 58, 12);
    nvgFillColor(vg, shade(body));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, 28, 39, 64, 42, 7);
    nvgFillColor(vg, shade(screen));
    nvgFill(vg);

    // The face
    bool blink = std::fmod(seconds, 3.4f) < 0.14f;
    float look = mood == Mood::SEARCHING ? 6 * std::sin(seconds * 1.7f) : 0;
    nvgStrokeWidth(vg, 3);
    nvgStrokeColor(vg, shade(light));
    nvgBeginPath(vg);
    if (mood == Mood::DIZZY) {
        for (float eye : {48.0f, 72.0f}) {
            line(eye - 4, 52, eye + 4, 60);
            line(eye + 4, 52, eye - 4, 60);
        }
        nvgMoveTo(vg, 50, 72);
        nvgBezierTo(vg, 54, 66, 57, 66, 60, 71);
        nvgBezierTo(vg, 63, 76, 66, 76, 70, 70);
    } else if (mood == Mood::SLEEPING) {
        for (float eye : {48.0f, 72.0f}) {
            nvgMoveTo(vg, eye - 5, 56);
            nvgQuadTo(vg, eye, 61, eye + 5, 56);
        }
        line(57, 70, 63, 70);
    } else {
        if (blink) {
            line(48 + look - 4, 56, 48 + look + 4, 56);
            line(72 + look - 4, 56, 72 + look + 4, 56);
        }
        nvgMoveTo(vg, 53 + look, mood == Mood::HAPPY ? 67 : 69);
        nvgQuadTo(vg, 60 + look, mood == Mood::HAPPY ? 76 : 73, 67 + look, mood == Mood::HAPPY ? 67 : 69);
    }
    nvgStroke(vg);
    if ((mood == Mood::SEARCHING || mood == Mood::HAPPY) && !blink) {
        nvgBeginPath(vg);
        nvgCircle(vg, 48 + look, 56, 5);
        nvgCircle(vg, 72 + look, 56, 5);
        nvgFillColor(vg, shade(light));
        nvgFill(vg);
    }

    if (mood == Mood::SLEEPING) {
        for (int i = 0; i < 2; i++) {
            float progress = std::fmod(seconds * 0.35f + i * 0.5f, 1.0f);
            float size     = 5 + 5 * progress;
            float x        = 96 + 12 * progress, y = 24 - 24 * progress;
            nvgBeginPath(vg);
            nvgMoveTo(vg, x, y);
            nvgLineTo(vg, x + size, y);
            nvgLineTo(vg, x, y + size);
            nvgLineTo(vg, x + size, y + size);
            nvgStrokeWidth(vg, 2);
            nvgStrokeColor(vg, shade(light, std::sin(progress * NVG_PI)));
            nvgStroke(vg);
        }
    }
    nvgLineCap(vg, NVG_BUTT);
    nvgLineJoin(vg, NVG_MITER);
    nvgRestore(vg);
}

brls::View* MascotView::create() { return new MascotView(); }
