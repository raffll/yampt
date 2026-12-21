#pragma once

#include "translator_state_dump.hpp"
#include "window_panels.hpp"
#include <string>

namespace translator_state_dump {

struct step_outcome_t
{
	bool ok = true;
	std::string error;
};

// Drives the window through the same code path as the user's action. A lookup that finds nothing fails the step.
step_outcome_t run_step(const step_t & step, window_panels_t & panels);

} // namespace translator_state_dump
