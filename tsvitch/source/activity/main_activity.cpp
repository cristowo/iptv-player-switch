/*
    Copyright 2020-2021 natinusala

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <borealis/core/touch/tap_gesture.hpp>

#include <algorithm>

#include <borealis/core/thread.hpp>
#include <borealis/views/dialog.hpp>

#include "activity/main_activity.hpp"
#include "api/tmdb.hpp"
#include "core/Catalog.hpp"
#include "core/DownloadManager.hpp"
#include "utils/activity_helper.hpp"
#include "utils/dialog_helper.hpp"
#include "view/custom_button.hpp"
#include "view/auto_tab_frame.hpp"
#include "view/svg_image.hpp"

using namespace brls::literals;

MainActivity::MainActivity() {
    brls::Logger::info("MainActivity constructor called");
}

MainActivity::~MainActivity() { brls::Logger::debug("del MainActivity"); }

void MainActivity::onContentAvailable() {
    brls::Logger::info("MainActivity::onContentAvailable() called");
    
    // Controlla la connettività internet
    bool hasInternet = brls::Application::getPlatform()->hasEthernetConnection() || 
                      brls::Application::getPlatform()->hasWirelessConnection();
    
    if (!hasInternet) {
        brls::Logger::info("No internet connection detected, navigating to Downloads tab");
        // Se non c'è internet, vai direttamente al tab Downloads (indice 2)
        if (this->tabFrame) {
            this->tabFrame->focusTab(3);  // Downloads: after Home, Discover and Favorites
        }
    }
    for (auto button : {brls::BUTTON_BACK, brls::BUTTON_START})
        this->registerAction(
            "Settings", button,
            [this](brls::View* view) -> bool {
                this->openSettings();
                return true;
            },
            true);

    this->settingBtn->registerClickAction([this](brls::View* view) -> bool {
        this->openSettings();
        return true;
    });

    // The side menu is the last stop of B: it asks before the app closes
    this->registerAction("hints/exit"_i18n, brls::BUTTON_B, [](brls::View* view) -> bool {
        // A running download is paused when the app closes; it continues from the downloads screen later
        DownloadItem active;
        bool downloading = DownloadManager::instance().getActiveDownload(active);
        auto dialog = new brls::Dialog(downloading ? "tsvitch/download/exit_warning"_i18n : "hints/exit_hint"_i18n);
        dialog->addButton("hints/cancel"_i18n, []() {});
        dialog->addButton("hints/ok"_i18n, []() { brls::Application::quit(); });
        dialog->open();
        return true;
    });

    this->settingBtn->getFocusEvent()->subscribe([this](bool value) {
        // Safety check: ensure settingBtn still exists and has children
        try {
            if (!this->settingBtn.getView() || this->settingBtn->getChildren().empty()) {
                return;
            }
            
            SVGImage* image = dynamic_cast<SVGImage*>(this->settingBtn->getChildren()[0]);
            if (!image) return;
            if (value) {
                image->setImageFromSVGRes("svg/ico-setting-activate.svg");
                //wait
            } else {
                image->setImageFromSVGRes("svg/ico-setting.svg");
            }
        } catch (...) {
            // Ignore any exceptions from accessing destroyed objects
        }
    });

    this->settingBtn->setCustomNavigation([this](brls::FocusDirection direction) {
        // Safety check: ensure tabFrame still exists
        try {
            if (!this->tabFrame.getView()) {
                return (brls::View*)nullptr;
            }
            
            if (tabFrame->getSideBarPosition() == AutoTabBarPosition::LEFT) {
                if (direction == brls::FocusDirection::RIGHT) {
                    return (brls::View*)this->tabFrame->getActiveTab();
                }
            } else if (tabFrame->getSideBarPosition() == AutoTabBarPosition::TOP) {
                if (direction == brls::FocusDirection::DOWN) {
                    return (brls::View*)this->tabFrame->getActiveTab();
                }
            }
            return (brls::View*)nullptr;
        } catch (...) {
            return (brls::View*)nullptr;
        }
    });
    this->settingBtn->addGestureRecognizer(new brls::TapGestureRecognizer(this->settingBtn));

    // The catalogue's TMDB data (genres, lists) is fetched in the background once the start is over: the missing
    // lists and the account check go first
    brls::delay(12000, []() {
        Catalog::instance().ensureLoaded();
        tsvitch::TmdbService::instance().refresh();
    });
}

void MainActivity::openSettings() {
    Intent::openSettings([this]() {
        if (!this->settingBtn->isFocused()) this->resetSettingIcon();
        // The view that had the focus may be gone: another account loads other lists, and "Open settings" itself
        // disappears once there is an account. No button would move the focus from there.
        for (brls::View* view = brls::Application::getCurrentFocus(); view; view = view->getParent()) {
            bool shown = view->getVisibility() == brls::Visibility::VISIBLE;
            if (auto* parent = view->getParent(); shown && parent) {
                auto& children = parent->getChildren();
                shown          = std::find(children.begin(), children.end(), view) != children.end();
            }
            if (shown) continue;
            brls::View* tab = this->tabFrame->getActiveTab();
            brls::View* next = tab ? tab->getDefaultFocus() : nullptr;
            brls::Application::giveFocus(next ? next : this->tabFrame->getSidebar()->getDefaultFocus());
            return;
        }
    });
}

void MainActivity::resetSettingIcon() {
    // Safety check: ensure settingBtn still exists and has children
    try {
        if (!this->settingBtn.getView() || this->settingBtn->getChildren().empty()) {
            return;
        }
        
        SVGImage* image = dynamic_cast<SVGImage*>(this->settingBtn->getChildren()[0]);
        if (!image) return;

        image->setImageFromSVGRes("svg/ico-setting.svg");
    } catch (...) {
        // Ignore any exceptions from accessing destroyed objects
    }
}