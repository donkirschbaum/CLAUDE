/* Catalogue variant: also builds the original widget tree once, off screen, to learn which controls and jacks
   a module really uses, in which reading order, and which buttons are momentary. No artwork is kept. GPL-3.0-or-later. */
#pragma once
#include <app/ModuleWidget.hpp>
#include <engine/Module.hpp>
#include "DistrhoUtils.hpp"
namespace rack {
struct CardinalPluginModelHelper : plugin::Model {
    virtual app::ModuleWidget* createModuleWidgetFromEngineLoad(engine::Module*) { return nullptr; }
    virtual void removeCachedModuleWidget(engine::Module*) {}
};
template <class TModule, class TModuleWidget>
struct SamModel : CardinalPluginModelHelper {
    SamModel(const std::string& s) { this->slug = s; }
    engine::Module* createModule() override { engine::Module* m = new TModule; m->model = this; return m; }
    app::ModuleWidget* createModuleWidget(engine::Module* m) override { auto* w = new TModuleWidget(dynamic_cast<TModule*>(m)); w->model = this; return w; }
};
template <class TModule, class TModuleWidget>
SamModel<TModule, TModuleWidget>* createModel(const std::string slug) { return new SamModel<TModule, TModuleWidget>(slug); }
}
#define createModel createModelOldVCV
#include SAM_RACK_HELPERS
#undef createModel
