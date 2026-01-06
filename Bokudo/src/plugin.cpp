#include "plugin.hpp"

Plugin* pluginInstance;

void init(Plugin* p) {
    pluginInstance = p;

    // Add models defined in this plugin
    p->addModel(modelBokudoCanvas);
}
