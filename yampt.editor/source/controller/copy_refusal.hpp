#pragma once
#include <string>
#include <QString>

namespace copy_refusal {

struct action_state_t
{
bool greyed = false;
QString tooltip;
};

// Greyed with the refusal as tooltip when the refusal is not empty; otherwise the action stays as it is.
action_state_t action_state(const std::string & refusal);

std::string log_line(const std::string & record_id, const std::string & refusal);

}
