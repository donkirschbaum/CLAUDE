/* Run-time variant of Rack's helpers.hpp (GPL-3.0-or-later, (C) VCV / DISTRHO).
   createModel() only instantiates the DSP class. The panel class is never referenced,
   so the linker drops all original panel code; the UI draws its own panels. */
#pragma once
#include <app/ModuleWidget.hpp>
#include <engine/Module.hpp>
#include "DistrhoUtils.hpp"
namespace rack {
struct CardinalPluginModelHelper : plugin::Model {
    virtual app::ModuleWidget* createModuleWidgetFromEngineLoad(engine::Module*) { return nullptr; }
    virtual void removeCachedModuleWidget(engine::Module*) {}
};
template <class TModule>
struct SamModel : CardinalPluginModelHelper {
    SamModel(const std::string& s) { this->slug = s; }
    engine::Module* createModule() override { engine::Module* m = new TModule; m->model = this; return m; }
    app::ModuleWidget* createModuleWidget(engine::Module*) override { return nullptr; }
};
template <class TModule, class TModuleWidget>
SamModel<TModule>* createModel(const std::string slug) { return new SamModel<TModule>(slug); }
}
#define createModel createModelOldVCV
#include SAM_RACK_HELPERS
#undef createModel
