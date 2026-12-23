

#include "fragment/home_discover.hpp"
#include "fragment/home_live.hpp"
#include "fragment/home_history.hpp"
#include "fragment/home_favorites.hpp"
#include "fragment/home_downloads.hpp"

#include "utils/config_helper.hpp"

#include "view/auto_tab_frame.hpp"
#include "view/video_view.hpp"
#include "view/user_info.hpp"
#include "view/text_box.hpp"
#include "view/expandable_box.hpp"
#include "view/qr_image.hpp"
#include "view/svg_image.hpp"
#include "view/download_item_cell.hpp"

#include "view/recycling_grid.hpp"
#include "view/loading_ring.hpp"
#include "view/mascot.hpp"
#include "view/progress_line.hpp"
#include "view/grid_dropdown.hpp"

#include "view/video_progress_slider.hpp"
#include "view/gallery_view.hpp"
#include "view/custom_button.hpp"
#include "view/animation_image.hpp"
#include "view/button_close.hpp"
#include "view/check_box.hpp"
#include "view/video_profile.hpp"
#include "view/selector_cell.hpp"
#include "view/hint_label.hpp"
#include "view/mpv_core.hpp"
#include "view/contributors_view.hpp"
#include "view/sponsors_view.hpp"

void Register::initCustomView() {
    brls::Application::registerXMLView("AutoTabFrame", AutoTabFrame::create);
    brls::Application::registerXMLView("RecyclingGrid", RecyclingGrid::create);
    brls::Application::registerXMLView("LoadingRing", LoadingRing::create);
    brls::Application::registerXMLView("Mascot", MascotView::create);
    brls::Application::registerXMLView("ProgressLine", ProgressLine::create);
    brls::Application::registerXMLView("VideoView", VideoView::create);
    brls::Application::registerXMLView("VideoProfile", VideoProfile::create);
    brls::Application::registerXMLView("QRImage", QRImage::create);
    brls::Application::registerXMLView("SVGImage", SVGImage::create);
    brls::Application::registerXMLView("TextBox", TextBox::create);
    brls::Application::registerXMLView("ExpandableBox", ExpandableBox::create);
    brls::Application::registerXMLView("VideoProgressSlider", VideoProgressSlider::create);
    brls::Application::registerXMLView("GalleryView", GalleryView::create);
    brls::Application::registerXMLView("CustomButton", CustomButton::create);
    brls::Application::registerXMLView("HintLabel", HintLabel::create);
    brls::Application::registerXMLView("ContributorsView", ContributorsView::create);
    brls::Application::registerXMLView("SponsorsView", SponsorsView::create);

    brls::Application::registerXMLView("UserInfoView", UserInfoView::create);

    brls::Application::registerXMLView("ButtonClose", ButtonClose::create);
    brls::Application::registerXMLView("CheckBox", BiliCheckBox::create);
    brls::Application::registerXMLView("SelectorCell", TsVitchSelectorCell::create);
    brls::Application::registerXMLView("AnimationImage", AnimationImage::create);
    brls::Application::registerXMLView("DownloadItemCell", DownloadItemCell::create);

    brls::Application::registerXMLView("HomeLive", HomeLive::create);
    brls::Application::registerXMLView("HomeDiscover", HomeDiscover::create);
    brls::Application::registerXMLView("HomeHistory", HomeHistory::create);
    brls::Application::registerXMLView("HomeFavorites", HomeFavorites::create);
    brls::Application::registerXMLView("HomeDownloads", HomeDownloads::create);
}

void Register::initCustomTheme() {
    // Black, with orange for what is chosen and yellow for what has the focus
    const NVGcolor black = nvgRGB(0, 0, 0), panel = nvgRGB(17, 17, 17), white = nvgRGB(255, 255, 255);
    const NVGcolor orange = nvgRGB(255, 145, 0), yellow = nvgRGB(255, 204, 0), line = nvgRGB(44, 44, 44);
    const std::pair<const char*, NVGcolor> blacks[] = {
        {"brls/clear", black},  // the screens; the background below is that of dialogs and menus over them
        {"brls/background", nvgRGB(20, 20, 20)},
        {"brls/text_disabled", nvgRGB(120, 120, 120)},
        {"brls/highlight/background", nvgRGB(30, 24, 6)},
        {"brls/applet_frame/separator", line},
        {"brls/sidebar/background", black},
        {"brls/sidebar/separator", line},
        {"brls/header/border", line},
        {"brls/header/rectangle", orange},
        {"brls/button/primary_disabled_background", panel},
        {"brls/button/default_enabled_background", panel},
        {"brls/button/default_disabled_background", panel},
        {"brls/slider/line_empty", nvgRGB(70, 70, 70)},
        {"brls/slider/pointer_color", white},
        {"brls/slider/pointer_border_color", orange},
        {"brls/accent", yellow},
        {"brls/list/listItem_value_color", yellow},
        {"brls/button/highlight_enabled_text", yellow},
        {"brls/button/highlight_disabled_text", yellow},
    };
    for (const auto& [name, color] : blacks) brls::Theme::getDarkTheme().addColor(name, color);
    for (auto* theme : {&brls::Theme::getLightTheme(), &brls::Theme::getDarkTheme()}) {
        theme->addColor("brls/highlight/color1", orange);
        theme->addColor("brls/highlight/color2", yellow);
        theme->addColor("brls/click_pulse", nvgRGBA(255, 145, 0, 60));
        theme->addColor("brls/sidebar/active_item", orange);
        theme->addColor("brls/slider/line_filled", orange);
        theme->addColor("brls/button/primary_enabled_background", orange);
        theme->addColor("brls/button/primary_enabled_text", black);
    }

    brls::Theme::getLightTheme().addColor("color/grey_1", nvgRGB(245, 246, 247));
    brls::Theme::getDarkTheme().addColor("color/grey_1", nvgRGB(22, 22, 22));

    brls::Theme::getLightTheme().addColor("color/grey_2", nvgRGB(245, 245, 245));
    brls::Theme::getDarkTheme().addColor("color/grey_2", nvgRGB(22, 22, 22));

    brls::Theme::getLightTheme().addColor("color/grey_3", nvgRGBA(200, 200, 200, 16));
    brls::Theme::getDarkTheme().addColor("color/grey_3", nvgRGB(30, 30, 30));

    brls::Theme::getLightTheme().addColor("color/grey_4", nvgRGBA(48, 48, 48, 10));
    brls::Theme::getDarkTheme().addColor("color/grey_4", nvgRGB(17, 17, 17));

    brls::Theme::getLightTheme().addColor("font/grey", nvgRGB(148, 153, 160));
    brls::Theme::getDarkTheme().addColor("font/grey", nvgRGB(160, 160, 160));

    brls::Theme::getLightTheme().addColor("color/yellow_1", nvgRGB(253, 246, 230));
    brls::Theme::getDarkTheme().addColor("color/yellow_1", nvgRGB(38, 28, 0));

    brls::Theme::getLightTheme().addColor("font/yellow_1", nvgRGB(217, 118, 7));
    brls::Theme::getDarkTheme().addColor("font/yellow_1", nvgRGB(255, 200, 40));

    brls::Theme::getLightTheme().addColor("color/tsvitch", nvgRGB(255, 145, 0));
    brls::Theme::getDarkTheme().addColor("color/tsvitch", nvgRGB(255, 145, 0));

    brls::Theme::getLightTheme().addColor("color/link", nvgRGB(102, 147, 182));
    brls::Theme::getDarkTheme().addColor("color/link", nvgRGB(102, 147, 182));

    brls::Theme::getLightTheme().addColor("color/line", nvgRGB(208, 208, 208));
    brls::Theme::getDarkTheme().addColor("color/line", nvgRGB(44, 44, 44));

    brls::Theme::getLightTheme().addColor("color/pink_1", nvgRGB(252, 237, 241));
    brls::Theme::getDarkTheme().addColor("color/pink_1", nvgRGB(44, 27, 34));

    brls::Theme::getLightTheme().addColor("color/tip/red", nvgRGB(250, 88, 87));
    brls::Theme::getDarkTheme().addColor("color/tip/red", nvgRGB(211, 63, 64));

    brls::Theme::getLightTheme().addColor("color/white", nvgRGB(255, 255, 255));
    brls::Theme::getDarkTheme().addColor("color/white", nvgRGBA(255, 255, 255, 180));

    brls::Theme::getLightTheme().addColor("captioned_image/caption", nvgRGB(2, 176, 183));
    brls::Theme::getDarkTheme().addColor("captioned_image/caption", nvgRGB(51, 186, 227));
}

void Register::initCustomStyle() {
    brls::getStyle().addMetric("brls/animations/highlight", 200);

    if (brls::Application::ORIGINAL_WINDOW_HEIGHT == 544) {
        brls::getStyle().addMetric("tsvitch/grid/span/5", 4);
        brls::getStyle().addMetric("tsvitch/grid/span/4", 3);
        brls::getStyle().addMetric("tsvitch/grid/span/3", 2);
        brls::getStyle().addMetric("tsvitch/grid/span/2", 2);
        brls::getStyle().addMetric("tsvitch/player/width", 600);
        brls::getStyle().addMetric("tsvitch/player/bottom/font", 10);
        brls::getStyle().addMetric("tsvitch/comment/level/x", 30);
        brls::getStyle().addMetric("tsvitch/margin/20", 10);
        brls::getStyle().addMetric("tsvitch/about/qr", 150);
        brls::getStyle().addMetric("tsvitch/about/speech/width", 420);
        brls::getStyle().addMetric("tsvitch/about/speech/header", 495);
        brls::getStyle().addMetric("tsvitch/tab_frame/content_padding_top_bottom", 20);
        brls::getStyle().addMetric("tsvitch/mine/num", 18);
        brls::getStyle().addMetric("tsvitch/mine/type", 12);
        brls::getStyle().addMetric("tsvitch/setting/about/bottom", 0);
        brls::getStyle().addMetric("tsvitch/dynamic/video/card/padding", 10);
        brls::getStyle().addMetric("brls/tab_frame/content_padding_sides", 30);
    } else {
        switch (brls::Application::ORIGINAL_WINDOW_HEIGHT) {
            case 1080:
                brls::getStyle().addMetric("tsvitch/grid/span/5", 7);
                brls::getStyle().addMetric("tsvitch/grid/span/4", 6);
                brls::getStyle().addMetric("tsvitch/grid/span/3", 5);
                brls::getStyle().addMetric("tsvitch/grid/span/2", 4);
                break;
            case 900:
                brls::getStyle().addMetric("tsvitch/grid/span/5", 6);
                brls::getStyle().addMetric("tsvitch/grid/span/4", 5);
                brls::getStyle().addMetric("tsvitch/grid/span/3", 4);
                brls::getStyle().addMetric("tsvitch/grid/span/2", 3);
                break;
            case 720:
            default:
                brls::getStyle().addMetric("tsvitch/grid/span/5", 5);
                brls::getStyle().addMetric("tsvitch/grid/span/4", 4);
                brls::getStyle().addMetric("tsvitch/grid/span/3", 3);
                brls::getStyle().addMetric("tsvitch/grid/span/2", 2);
        }
        brls::getStyle().addMetric("tsvitch/player/width", brls::Application::ORIGINAL_WINDOW_WIDTH - 480);
        brls::getStyle().addMetric("tsvitch/player/bottom/font", 13);
        brls::getStyle().addMetric("tsvitch/comment/level/x", 45);
        brls::getStyle().addMetric("tsvitch/margin/20", 20);
        brls::getStyle().addMetric("tsvitch/about/qr", 200);
        brls::getStyle().addMetric("tsvitch/about/speech/width", 660);
        brls::getStyle().addMetric("tsvitch/about/speech/header", 760);
        brls::getStyle().addMetric("tsvitch/tab_frame/content_padding_top_bottom", 42);
        brls::getStyle().addMetric("tsvitch/mine/num", 24);
        brls::getStyle().addMetric("tsvitch/mine/type", 16);
        brls::getStyle().addMetric("tsvitch/setting/about/bottom", 50);
        brls::getStyle().addMetric("tsvitch/dynamic/video/card/padding", 20);
    }
}
