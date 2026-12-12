#pragma once

#include "openshd/app.hpp"

namespace openshd {

const char* result_name(Result result);
const char* menu_name(Menu menu);
void log_control(const App& app, const char* input, const char* change, Result result = Result::ok);

}  // namespace openshd
