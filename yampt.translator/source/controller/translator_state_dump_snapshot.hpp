#pragma once

#include "window_panels.hpp"
#include <QJsonObject>

namespace translator_state_dump {

// Reads the state of every panel the way the window shows it. Only reads: no setter, save or request is called.
QJsonObject snapshot_window(const window_panels_t & panels);

} // namespace translator_state_dump
