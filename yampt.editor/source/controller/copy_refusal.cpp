#include "copy_refusal.hpp"
#include <QCoreApplication>

namespace copy_refusal {

action_state_t action_state(const std::string & refusal)
{
if (refusal.empty())
return {};

return { .greyed = true,
     .tooltip = QCoreApplication::translate("yEditor", "Cannot copy: %1").arg(QString::fromStdString(refusal)) };
}

std::string log_line(const std::string & record_id, const std::string & refusal)
{
return "[warning] CELL \"" + record_id + "\" not copied, " + refusal;
}

}
